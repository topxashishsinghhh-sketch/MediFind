#pragma once
#include "crow.h"
#include <vector>
#include <string>
#include <unordered_set>

// CORS middleware with configurable origins, methods, headers
// Supports credentials, preflight caching, and Vary headers

class CORSMiddleware {
public:
    struct Config {
        std::vector<std::string> allowedOrigins;      // Exact origins or "*" for all
        std::vector<std::string> allowedMethods;      // GET, POST, PUT, DELETE, OPTIONS, PATCH
        std::vector<std::string> allowedHeaders;      // Request headers allowed
        std::vector<std::string> exposedHeaders;      // Headers exposed to frontend
        bool allowCredentials = false;                // Allow cookies/auth headers
        int maxAgeSeconds = 86400;                    // Preflight cache (24h)
        bool allowOriginRegex = false;                // Treat origins as regex patterns

        static Config development() {
            return Config{
                {"*"},                    // Allow all origins in dev
                {"GET", "POST", "PUT", "DELETE", "OPTIONS", "PATCH"},
                {"*"},                    // Allow all headers
                {"*"},                    // Expose all headers
                true,                     // Allow credentials
                86400
            };
        }

        static Config production(const std::vector<std::string>& origins) {
            return Config{
                origins,                  // Explicit allowed origins
                {"GET", "POST", "PUT", "DELETE", "OPTIONS", "PATCH"},
                {"Content-Type", "Authorization", "X-Requested-With", "Accept", "Origin"},
                {"X-Total-Count", "X-Rate-Limit-Remaining", "X-Rate-Limit-Reset"},
                true,
                86400
            };
        }
    };

private:
    Config config;
    std::unordered_set<std::string> originSet;  // For exact match

    bool isOriginAllowed(const std::string& origin) const;
    std::string getAllowedOrigin(const std::string& requestOrigin) const;

public:
    explicit CORSMiddleware(const Config& cfg) : config(cfg) {
        for (const auto& origin : config.allowedOrigins) {
            if (origin != "*") originSet.insert(origin);
        }
    }

    struct context {};

    void before_handle(crow::request& req, crow::response& res, context& /*ctx*/) {
        auto origin = req.get_header_value("Origin");
        auto allowedOrigin = getAllowedOrigin(origin);

        if (!allowedOrigin.empty()) {
            res.set_header("Access-Control-Allow-Origin", allowedOrigin);
            if (config.allowCredentials) {
                res.set_header("Access-Control-Allow-Credentials", "true");
            }
            // Vary header for caching
            res.set_header("Vary", "Origin");
        }

        // Handle preflight
        if (req.method == crow::HTTPMethod::Options) {
            if (!allowedOrigin.empty()) {
                res.set_header("Access-Control-Allow-Methods", join(config.allowedMethods, ", "));
                res.set_header("Access-Control-Allow-Headers", join(config.allowedHeaders, ", "));
                if (config.maxAgeSeconds > 0) {
                    res.set_header("Access-Control-Max-Age", std::to_string(config.maxAgeSeconds));
                }
                if (!config.exposedHeaders.empty()) {
                    res.set_header("Access-Control-Expose-Headers", join(config.exposedHeaders, ", "));
                }
            }
            res.code = 204;
            res.end();
        }
    }

    void after_handle(crow::request& req, crow::response& res, context& /*ctx*/) {
        auto origin = req.get_header_value("Origin");
        auto allowedOrigin = getAllowedOrigin(origin);

        if (!allowedOrigin.empty()) {
            res.set_header("Access-Control-Allow-Origin", allowedOrigin);
            if (config.allowCredentials) {
                res.set_header("Access-Control-Allow-Credentials", "true");
            }
            if (!config.exposedHeaders.empty()) {
                res.set_header("Access-Control-Expose-Headers", join(config.exposedHeaders, ", "));
            }
            res.set_header("Vary", "Origin");
        }
    }

private:
    static std::string join(const std::vector<std::string>& vec, const std::string& delimiter) {
        std::string result;
        for (size_t i = 0; i < vec.size(); ++i) {
            if (i > 0) result += delimiter;
            result += vec[i];
        }
        return result;
    }
};
