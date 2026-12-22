#include "crow.h"
#include "app_types.h"
#include "auth_service.h"
#include "user_service.h"
#include "security/rate_limiter.h"
#include <string>
#include <nlohmann/json.hpp>
#include <sstream>
#include <algorithm>

using json = nlohmann::json;

// Manual HTTP request body extractor - fallback for Crow parser bug on Windows
static std::string extractBodyFromRawRequest(const std::string& rawRequest) {
    size_t bodyStart = rawRequest.find("\r\n\r\n");
    if (bodyStart == std::string::npos) {
        bodyStart = rawRequest.find("\n\n");
    }
    if (bodyStart != std::string::npos) {
        return rawRequest.substr(bodyStart + 4);
    }
    return "";
}

// Parse form-urlencoded data (key=value&key2=value2)
static json parseFormUrlEncoded(const std::string& body) {
    json result;
    if (body.empty()) return result;
    
    std::stringstream ss(body);
    std::string pair;
    while (std::getline(ss, pair, '&')) {
        size_t eqPos = pair.find('=');
        if (eqPos != std::string::npos) {
            std::string key = pair.substr(0, eqPos);
            std::string value = pair.substr(eqPos + 1);
            
            auto urlDecode = [](const std::string& str) {
                std::string result;
                for (size_t i = 0; i < str.length(); ++i) {
                    if (str[i] == '%' && i + 2 < str.length()) {
                        std::string hex = str.substr(i + 1, 2);
                        char decoded = static_cast<char>(std::stoi(hex, nullptr, 16));
                        result += decoded;
                        i += 2;
                    } else if (str[i] == '+') {
                        result += ' ';
                    } else {
                        result += str[i];
                    }
                }
                return result;
            };
            
            result[urlDecode(key)] = urlDecode(value);
        }
    }
    return result;
}

// Parse query string parameters from URL (e.g., "?email=foo&password=bar")
static json parseQueryString(const std::string& url) {
    json result;
    size_t queryStart = url.find('?');
    if (queryStart == std::string::npos) {
        std::cout << "[DEBUG] parseQueryString: no '?' found in url: " << url << std::endl;
        return result;
    }
    
    std::string query = url.substr(queryStart + 1);
    std::cout << "[DEBUG] parseQueryString: extracted query: " << query << std::endl;
    json parsed = parseFormUrlEncoded(query);
    std::cout << "[DEBUG] parseQueryString: parsed result: " << parsed.dump() << std::endl;
    return parsed;
}

// Enhanced JSON parser with form-urlencoded fallback and manual raw body extraction
static json parseJsonBodyEnhanced(const crow::request& req) {
    // Try parsed body first
    if (!req.body.empty()) {
        try {
            return json::parse(req.body);
        } catch (...) {
            std::string contentType = req.get_header_value("Content-Type");
            if (contentType.find("application/x-www-form-urlencoded") != std::string::npos) {
                return parseFormUrlEncoded(req.body);
            }
            json result;
            std::string cleaned = req.body;
            if (!cleaned.empty() && cleaned.front() == '{') cleaned.erase(0, 1);
            if (!cleaned.empty() && cleaned.back() == '}') cleaned.pop_back();

            size_t pos = 0;
            while (pos < cleaned.size()) {
                size_t keyStart = pos;
                while (keyStart < cleaned.size() && (cleaned[keyStart] == ' ' || cleaned[keyStart] == '\t')) keyStart++;
                size_t keyEnd = cleaned.find(':', keyStart);
                if (keyEnd == std::string::npos) break;
                std::string key = cleaned.substr(keyStart, keyEnd - keyStart);
                key.erase(0, key.find_first_not_of(" \t"));
                key.erase(key.find_last_not_of(" \t") + 1);
                if (key.front() == '"') key = key.substr(1, key.size() - 2);

                size_t valStart = keyEnd + 1;
                while (valStart < cleaned.size() && (cleaned[valStart] == ' ' || cleaned[valStart] == '\t')) valStart++;
                size_t valEnd = cleaned.find(',', valStart);
                if (valEnd == std::string::npos) valEnd = cleaned.size();
                std::string val = cleaned.substr(valStart, valEnd - valStart);
                val.erase(0, val.find_first_not_of(" \t"));
                val.erase(val.find_last_not_of(" \t") + 1);
                if (val.front() == '"') val = val.substr(1, val.size() - 2);

                result[key] = val;
                pos = valEnd + 1;
            }
            return result;
        }
    }
    
    // Fallback: manually extract body from raw HTTP request (Windows parser workaround)
    if (!req.raw_body.empty()) {
        std::string manualBody = extractBodyFromRawRequest(req.raw_body);
        std::cout << "[DEBUG] Manual body extraction: '" << manualBody << "'" << std::endl;
        if (!manualBody.empty()) {
            std::string contentType = req.get_header_value("Content-Type");
            try {
                return json::parse(manualBody);
            } catch (...) {
                if (contentType.find("application/x-www-form-urlencoded") != std::string::npos) {
                    return parseFormUrlEncoded(manualBody);
                }
            }
        }
    }
    
    return json();
}

// Rate limiters (defined in main.cpp, declared extern)
extern RateLimiter authLoginLimiter;
extern RateLimiter authRegisterLimiter;
extern RateLimiter authRefreshLimiter;

static std::string getClientIdentifier(const crow::request& req) {
    auto forwarded = req.get_header_value("X-Forwarded-For");
    if (!forwarded.empty()) {
        size_t comma = forwarded.find(',');
        if (comma != std::string::npos) forwarded = forwarded.substr(0, comma);
        return forwarded;
    }
    return req.remote_ip_address;
}

template<typename Limiter>
bool checkRateLimit(Limiter& limiter, const crow::request& req, crow::response& res) {
    auto identifier = getClientIdentifier(req);
    std::cout << "[DEBUG] checkRateLimit called, identifier: '" << identifier << "'" << std::endl;
    auto result = limiter.check(identifier);
    std::cout << "[DEBUG] Rate limit result: allowed=" << result.allowed << ", remaining=" << result.remaining << ", reset=" << result.resetSeconds << std::endl;
    res.set_header("X-Rate-Limit-Limit", std::to_string(limiter.getMaxRequests()));
    res.set_header("X-Rate-Limit-Remaining", std::to_string(result.remaining));
    res.set_header("X-Rate-Limit-Reset", std::to_string(result.resetSeconds));
    if (!result.allowed) {
        json errorBody;
        errorBody["error"] = "Rate limit exceeded";
        errorBody["retryAfter"] = result.resetSeconds;
        res.code = 429;
        res.body = errorBody.dump();
        res.end();
        return false;
    }
    return true;
}

static std::string getJsonString(const json& j, const std::string& key, const std::string& defaultVal = "") {
    if (j.contains(key) && j[key].is_string()) return j[key].get<std::string>();
    return defaultVal;
}

void setupAuthRoutes(MediFindApp& app, AuthService& authService, UserService& /*userService*/) {

    // POST /api/auth/register
    CROW_ROUTE(app, "/api/auth/register").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req, crow::response& res) {
            if (!checkRateLimit(authRegisterLimiter, req, res)) return;
            
            // Try query string parameters first (workaround for Crow body parsing issue)
            auto queryJson = parseQueryString(req.raw_url);
            std::string email = getJsonString(queryJson, "email");
            std::string password = getJsonString(queryJson, "password");
            std::string fullName = getJsonString(queryJson, "fullName");
            std::string phone = getJsonString(queryJson, "phone");
            std::string roleStr = getJsonString(queryJson, "role");
            
            // If not in query string, try JSON body
            if (email.empty() || password.empty() || fullName.empty()) {
                auto bodyJson = parseJsonBodyEnhanced(req);
                if (email.empty()) email = getJsonString(bodyJson, "email");
                if (password.empty()) password = getJsonString(bodyJson, "password");
                if (fullName.empty()) fullName = getJsonString(bodyJson, "fullName");
                if (phone.empty()) phone = getJsonString(bodyJson, "phone");
                if (roleStr.empty()) roleStr = getJsonString(bodyJson, "role");
            }

            if (email.empty() || password.empty() || fullName.empty()) {
                json errorBody;
                errorBody["error"] = "Email, password, and full name are required.";
                res.code = 400;
                res.body = errorBody.dump();
                res.end();
                return;
            }

            UserRole role = UserRole::Customer;
            if (roleStr == "admin") role = UserRole::Admin;
            else if (roleStr == "employee") role = UserRole::Employee;

            auto result = authService.registerUser(email, password, fullName, phone, role);
            if (!result.success) {
                json errorBody;
                errorBody["error"] = result.error;
                res.code = 400;
                res.body = errorBody.dump();
                res.end();
                return;
            }
            json body;
            body["accessToken"] = result.accessToken;
            body["refreshToken"] = result.refreshToken;
            body["user"] = result.user.toJson();
            body["message"] = "Registration successful";
            res.code = 201;
            res.body = body.dump();
            res.end();
        }
    );

    // POST /api/auth/login - supports both JSON body and query parameters
    CROW_ROUTE(app, "/api/auth/login").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req, crow::response& res) {
            if (!checkRateLimit(authLoginLimiter, req, res)) return;
            
            std::cout << "[DEBUG] raw_url: '" << req.raw_url << "'" << std::endl;
            std::cout << "[DEBUG] url: '" << req.url << "'" << std::endl;
            std::cout << "[DEBUG] url_params: " << req.url_params << std::endl;
            std::cout << "[DEBUG] req.body: '" << req.body << "'" << std::endl;
            std::cout << "[DEBUG] req.body.size(): " << req.body.size() << std::endl;
            std::cout << "[DEBUG] req.raw_body: '" << req.raw_body << "'" << std::endl;
            std::cout << "[DEBUG] req.raw_body.size(): " << req.raw_body.size() << std::endl;
            
            // Print all headers
            std::cout << "[DEBUG] Headers:" << std::endl;
            for (auto& h : req.headers) {
                std::cout << "  " << h.first << ": " << h.second << std::endl;
            }
            
            std::string email, password;
            
            // Try to get from query string parameters first (workaround for Crow body parsing issue)
            auto queryJson = parseQueryString(req.raw_url);
            std::cout << "[DEBUG] Query string params: " << queryJson.dump() << std::endl;
            email = getJsonString(queryJson, "email");
            password = getJsonString(queryJson, "password");
            
            // If not in query string, try JSON body
            if (email.empty() || password.empty()) {
                std::cout << "[DEBUG] Trying JSON body parsing..." << std::endl;
                auto bodyJson = parseJsonBodyEnhanced(req);
                if (email.empty()) email = getJsonString(bodyJson, "email");
                if (password.empty()) password = getJsonString(bodyJson, "password");
            }
            
            std::cout << "[DEBUG] Final email: '" << email << "', password: '" << (password.empty() ? "(empty)" : "***") << "'" << std::endl;

            auto result = authService.login(email, password);
            if (!result.success) {
                json errorBody;
                errorBody["error"] = result.error;
                res.code = 401;
                res.body = errorBody.dump();
                res.end();
                return;
            }
            json body;
            body["accessToken"] = result.accessToken;
            body["refreshToken"] = result.refreshToken;
            body["user"] = result.user.toJson();
            body["message"] = "Login successful";
            res.code = 200;
            res.body = body.dump();
            res.end();
        }
    );

    // POST /api/auth/refresh
    CROW_ROUTE(app, "/api/auth/refresh").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req, crow::response& res) {
            if (!checkRateLimit(authRefreshLimiter, req, res)) return;
            
            auto bodyJson = parseJsonBodyEnhanced(req);
            std::string refreshToken = getJsonString(bodyJson, "refreshToken");

            if (refreshToken.empty()) {
                json errorBody;
                errorBody["error"] = "Refresh token is required.";
                res.code = 400;
                res.body = errorBody.dump();
                res.end();
                return;
            }

            auto result = authService.refreshToken(refreshToken);
            if (!result.success) {
                json errorBody;
                errorBody["error"] = result.error;
                res.code = 401;
                res.body = errorBody.dump();
                res.end();
                return;
            }
            json body;
            body["accessToken"] = result.accessToken;
            body["refreshToken"] = result.refreshToken;
            body["user"] = result.user.toJson();
            body["message"] = "Token refreshed";
            res.code = 200;
            res.body = body.dump();
            res.end();
        }
    );

    // GET /api/auth/me
    CROW_ROUTE(app, "/api/auth/me").methods(crow::HTTPMethod::Get)(
        [&](const crow::request& req) {
            auto authHeader = req.get_header_value("Authorization");
            if (authHeader.empty()) {
                json errorBody;
                errorBody["error"] = "Authentication required";
                return crow::response(401, errorBody.dump());
            }
            std::string prefix = "Bearer ";
            if (authHeader.rfind(prefix, 0) != 0) {
                json errorBody;
                errorBody["error"] = "Invalid authorization header";
                return crow::response(401, errorBody.dump());
            }
            std::string token = authHeader.substr(prefix.size());
            auto optUser = authService.validateToken(token);
            if (!optUser.has_value()) {
                json errorBody;
                errorBody["error"] = "Invalid or expired token";
                return crow::response(401, errorBody.dump());
            }
            json body;
            body["user"] = optUser.value().toJson();
            return crow::response(200, body.dump());
        }
    );

    // POST /api/auth/logout
    CROW_ROUTE(app, "/api/auth/logout").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req) {
            auto authHeader = req.get_header_value("Authorization");
            std::string accessToken = "";
            std::string refreshToken = "";

            if (!authHeader.empty()) {
                std::string prefix = "Bearer ";
                if (authHeader.rfind(prefix, 0) == 0) {
                    accessToken = authHeader.substr(prefix.size());
                }
            }

            // Also check for refresh token in body
            auto bodyJson = parseJsonBodyEnhanced(req);
            refreshToken = getJsonString(bodyJson, "refreshToken");

            authService.logout(accessToken, refreshToken);
            json body;
            body["message"] = "Logged out";
            return crow::response(200, body.dump());
        }
    );
}