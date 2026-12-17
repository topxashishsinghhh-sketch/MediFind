#pragma once
#include "crow.h"
#include "auth_service.h"
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

using json = nlohmann::json;

struct AuthContext {
    bool authenticated = false;
    User user;
};

struct AuthMiddleware {
    AuthService* authService = nullptr;

    struct context {
        std::optional<AuthContext> auth;
    };

    void before_handle(crow::request& req, crow::response& /*res*/, context& ctx) {
        ctx.auth = std::nullopt;
        if (!authService) return;

        auto authHeader = req.get_header_value("Authorization");
        if (authHeader.empty()) return;

        const std::string prefix = "Bearer ";
        if (authHeader.rfind(prefix, 0) == 0) {
            std::string token = authHeader.substr(prefix.size());
            auto optUser = authService->validateToken(token);
            if (optUser.has_value()) {
                AuthContext ac;
                ac.authenticated = true;
                ac.user = optUser.value();
                ctx.auth = ac;
            }
        }
    }

    void after_handle(crow::request& /*req*/, crow::response& /*res*/, context& /*ctx*/) {}
};

inline crow::response jsonResponse(int status, const json& body) {
    crow::response res(status, body.dump());
    res.set_header("Content-Type", "application/json");
    return res;
}

inline crow::response errorResponse(int status, const std::string& message) {
    return jsonResponse(status, json{{"error", message}});
}

inline bool parseJsonBody(const crow::request& req, json& out, crow::response& errRes) {
    if (req.body.empty()) {
        errRes = errorResponse(400, "Request body is required");
        return false;
    }
    try {
        out = json::parse(req.body);
        if (!out.is_object()) {
            errRes = errorResponse(400, "JSON body must be an object");
            return false;
        }
        return true;
    } catch (const json::parse_error&) {
        errRes = errorResponse(400, "Invalid JSON payload");
        return false;
    }
}

inline bool requireAuthenticated(const AuthMiddleware::context& ctx, crow::response& errRes) {
    if (!ctx.auth || !ctx.auth->authenticated) {
        errRes = errorResponse(401, "Authentication required");
        return false;
    }
    return true;
}

inline bool requireStaff(const AuthMiddleware::context& ctx, crow::response& errRes) {
    if (!requireAuthenticated(ctx, errRes)) return false;
    UserRole r = ctx.auth->user.role;
    if (r != UserRole::Employee && r != UserRole::Admin) {
        errRes = errorResponse(403, "Staff or admin privileges required");
        return false;
    }
    return true;
}

inline bool requireAdmin(const AuthMiddleware::context& ctx, crow::response& errRes) {
    if (!requireAuthenticated(ctx, errRes)) return false;
    if (ctx.auth->user.role != UserRole::Admin) {
        errRes = errorResponse(403, "Administrator privileges required");
        return false;
    }
    return true;
}
