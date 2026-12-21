#pragma once
#include "crow.h"
#include "auth_service.h"
#include <string>
#include <optional>

// JWT Authentication Middleware
// Validates JWT tokens and attaches user to request context

class JWTAuthMiddleware {
public:
    struct Config {
        bool optional = false;  // If true, missing/invalid token doesn't return 401
        std::vector<std::string> excludedPaths;  // Paths to skip auth
    };

    struct context {
        std::optional<User> user;
        std::string token;
        bool authenticated = false;
    };

private:
    AuthService& authService;
    Config config;

    bool isExcluded(const std::string& path) const {
        for (const auto& excluded : config.excludedPaths) {
            if (path == excluded || (excluded.back() == '*' && path.rfind(excluded.substr(0, excluded.size() - 1), 0) == 0)) {
                return true;
            }
        }
        return false;
    }

public:
    JWTAuthMiddleware(AuthService& svc, const Config& cfg = Config{})
        : authService(svc), config(cfg) {}

    void before_handle(crow::request& req, crow::response& res, context& ctx) {
        // Skip auth for excluded paths
        if (isExcluded(req.url)) {
            return;
        }

        auto authHeader = req.get_header_value("Authorization");
        if (authHeader.empty()) {
            if (!config.optional) {
                res.code = 401;
                res.write("{\"error\":\"Authentication required\"}");
                res.end();
            }
            return;
        }

        std::string prefix = "Bearer ";
        if (authHeader.rfind(prefix, 0) != 0) {
            if (!config.optional) {
                res.code = 401;
                res.write("{\"error\":\"Invalid authorization header\"}");
                res.end();
            }
            return;
        }

        std::string token = authHeader.substr(prefix.size());
        auto optUser = authService.validateToken(token);

        if (!optUser.has_value()) {
            if (!config.optional) {
                res.code = 401;
                res.write("{\"error\":\"Invalid or expired token\"}");
                res.end();
            }
            return;
        }

        ctx.authenticated = true;
        ctx.user = optUser;
        ctx.token = token;
    }

    void after_handle(crow::request& /*req*/, crow::response& /*res*/, context& /*ctx*/) {}
};

// Role-based authorization middleware
class RoleAuthMiddleware {
public:
    struct context {
        bool authorized = false;
    };

private:
    UserRole requiredRole;

public:
    explicit RoleAuthMiddleware(UserRole role) : requiredRole(role) {}

    void before_handle(crow::request& req, crow::response& res, context& ctx) {
        // Get user from JWT middleware context
        auto* jwtCtx = req.get_context<JWTAuthMiddleware::context>();
        if (!jwtCtx || !jwtCtx->authenticated || !jwtCtx->user.has_value()) {
            res.code = 401;
            res.write("{\"error\":\"Authentication required\"}");
            res.end();
            return;
        }

        const User& user = jwtCtx->user.value();

        bool hasRole = false;
        switch (requiredRole) {
            case UserRole::Admin:
                hasRole = user.role == UserRole::Admin;
                break;
            case UserRole::Employee:
                hasRole = user.role == UserRole::Admin || user.role == UserRole::Employee;
                break;
            case UserRole::Customer:
                hasRole = true;  // All authenticated users have at least customer access
                break;
        }

        if (!hasRole) {
            res.code = 403;
            res.write("{\"error\":\"Insufficient permissions\"}");
            res.end();
            return;
        }

        ctx.authorized = true;
    }

    void after_handle(crow::request& /*req*/, crow::response& /*res*/, context& /*ctx*/) {}
};
