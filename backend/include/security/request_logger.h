#pragma once
#include "crow.h"
#include "security/structured_logger.h"
#include <chrono>
#include <string>
#include <sstream>

// Request logging middleware with structured logging
// Adds trace ID, logs request/response, measures latency

class RequestLoggerMiddleware {
private:
    StructuredLogger& logger;
    std::string serviceName;

    // Helper to convert crow::HTTPMethod to string
    static std::string methodToString(crow::HTTPMethod method) {
        switch (method) {
            case crow::HTTPMethod::Get: return "GET";
            case crow::HTTPMethod::Post: return "POST";
            case crow::HTTPMethod::Put: return "PUT";
            case crow::HTTPMethod::Delete: return "DELETE";
            case crow::HTTPMethod::Patch: return "PATCH";
            case crow::HTTPMethod::Options: return "OPTIONS";
            case crow::HTTPMethod::Head: return "HEAD";
            default: return "UNKNOWN";
        }
    }

public:
    explicit RequestLoggerMiddleware(StructuredLogger& log, const std::string& service = "medifind-backend")
        : logger(log), serviceName(service) {}

    struct context {
        std::chrono::steady_clock::time_point startTime;
        std::string traceId;
        std::string spanId;
    };

    void before_handle(crow::request& req, crow::response& /*res*/, context& ctx) {
        ctx.startTime = std::chrono::steady_clock::now();

        // Extract or generate trace ID
        auto traceHeader = req.get_header_value("X-Trace-ID");
        if (!traceHeader.empty()) {
            ctx.traceId = traceHeader;
        } else {
            ctx.traceId = StructuredLogger::genTraceId();
        }

        ctx.spanId = StructuredLogger::genSpanId();

        // Log incoming request
        logger.withContext("http", {}, ctx.traceId, ctx.spanId).info(
            "Incoming request: " + methodToString(req.method) + " " + req.raw_url + " (url: " + req.url + ")"
        );
    }

    void after_handle(crow::request& req, crow::response& res, context& ctx) {
        auto endTime = std::chrono::steady_clock::now();
        auto latencyMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            endTime - ctx.startTime).count();

        // Add trace headers to response
        res.set_header("X-Trace-ID", ctx.traceId);
        res.set_header("X-Span-ID", ctx.spanId);

        // Log response
        logger.logRequest(
            methodToString(req.method),
            req.url,
            res.code,
            latencyMs,
            ctx.traceId,
            {
                {"user_agent", req.get_header_value("User-Agent")},
                {"remote_ip", req.remote_ip_address}
            }
        );
    }
};
