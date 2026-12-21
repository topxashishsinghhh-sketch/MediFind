#pragma once
#include "crow.h"
#include <string>

// Security headers middleware
// Implements OWASP recommended headers

class SecurityHeadersMiddleware {
public:
    struct Config {
        // Content Security Policy
        std::string cspPolicy = "default-src 'self'; "
                                "script-src 'self' 'unsafe-inline' 'unsafe-eval'; "
                                "style-src 'self' 'unsafe-inline'; "
                                "img-src 'self' data: https:; "
                                "font-src 'self' data:; "
                                "connect-src 'self'; "
                                "frame-ancestors 'none'; "
                                "base-uri 'self'; "
                                "form-action 'self'";

        // HSTS - only enable behind HTTPS
        bool enableHSTS = true;
        int hstsMaxAge = 31536000;  // 1 year
        bool hstsIncludeSubdomains = true;
        bool hstsPreload = true;

        // Other headers
        bool enableXFrameOptions = true;
        std::string xFrameOptions = "DENY";

        bool enableXContentTypeOptions = true;

        bool enableReferrerPolicy = true;
        std::string referrerPolicy = "strict-origin-when-cross-origin";

        bool enablePermissionsPolicy = true;
        std::string permissionsPolicy = "geolocation=(), microphone=(), camera=()";

        bool enableXSSProtection = true;  // Legacy but harmless

        // Remove server header
        bool removeServerHeader = true;

        static Config development() {
            Config cfg;
            cfg.enableHSTS = false;  // No HSTS in dev (no HTTPS)
            cfg.cspPolicy = "default-src 'self' 'unsafe-inline' 'unsafe-eval' data: https:; "
                            "connect-src 'self' http://localhost:* ws://localhost:*; "
                            "frame-ancestors 'none'";
            return cfg;
        }

        static Config production() {
            return Config{};  // Use secure defaults
        }
    };

private:
    Config config;

public:
    explicit SecurityHeadersMiddleware(const Config& cfg = Config::production()) : config(cfg) {}

    struct context {};

    void before_handle(crow::request& /*req*/, crow::response& /*res*/, context& /*ctx*/) {}

    void after_handle(crow::request& /*req*/, crow::response& res, context& /*ctx*/) {
        // Content Security Policy
        if (!config.cspPolicy.empty()) {
            res.set_header("Content-Security-Policy", config.cspPolicy);
        }

        // HSTS (only if HTTPS)
        if (config.enableHSTS) {
            std::string hsts = "max-age=" + std::to_string(config.hstsMaxAge);
            if (config.hstsIncludeSubdomains) hsts += "; includeSubDomains";
            if (config.hstsPreload) hsts += "; preload";
            res.set_header("Strict-Transport-Security", hsts);
        }

        // X-Frame-Options
        if (config.enableXFrameOptions && !config.xFrameOptions.empty()) {
            res.set_header("X-Frame-Options", config.xFrameOptions);
        }

        // X-Content-Type-Options
        if (config.enableXContentTypeOptions) {
            res.set_header("X-Content-Type-Options", "nosniff");
        }

        // Referrer-Policy
        if (config.enableReferrerPolicy && !config.referrerPolicy.empty()) {
            res.set_header("Referrer-Policy", config.referrerPolicy);
        }

        // Permissions-Policy
        if (config.enablePermissionsPolicy && !config.permissionsPolicy.empty()) {
            res.set_header("Permissions-Policy", config.permissionsPolicy);
        }

        // X-XSS-Protection (legacy)
        if (config.enableXSSProtection) {
            res.set_header("X-XSS-Protection", "1; mode=block");
        }

        // Remove Server header
        if (config.removeServerHeader) {
            res.set_header("Server", "");
        }
    }
};
