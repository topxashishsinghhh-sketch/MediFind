#include "security/structured_logger.h"
#include <openssl/rand.h>
#include <thread>
#include <iostream>

StructuredLogger::StructuredLogger(const std::string& service, LogLevel level, bool jsonOutput, const std::string& filePath)
    : minLevel(level), serviceName(service), jsonOutput(jsonOutput), logFilePath(filePath) {
    if (!filePath.empty()) {
        fileStream.open(filePath, std::ios::app);
    }
}

StructuredLogger::~StructuredLogger() {
    if (fileStream.is_open()) {
        fileStream.flush();
        fileStream.close();
    }
}

std::string StructuredLogger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::TRACE: return "TRACE";
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO";
        case LogLevel::WARN:  return "WARN";
        case LogLevel::ERR:   return "ERROR";
        case LogLevel::FATAL_: return "FATAL";
    }
    return "UNKNOWN";
}

std::string StructuredLogger::currentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;

    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&timeT), "%Y-%m-%dT%H:%M:%S");
    oss << '.' << std::setfill('0') << std::setw(3) << ms.count() << 'Z';
    return oss.str();
}

std::string StructuredLogger::generateTraceId() {
    unsigned char bytes[16];
    RAND_bytes(bytes, 16);
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (int i = 0; i < 16; ++i) oss << std::setw(2) << static_cast<int>(bytes[i]);
    return oss.str();
}

std::string StructuredLogger::generateSpanId() {
    unsigned char bytes[8];
    RAND_bytes(bytes, 8);
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (int i = 0; i < 8; ++i) oss << std::setw(2) << static_cast<int>(bytes[i]);
    return oss.str();
}

void StructuredLogger::writeEntry(const LogEntry& entry) {
    std::string output;

    if (jsonOutput) {
        json j;
        j["timestamp"] = entry.timestamp;
        j["level"] = levelToString(entry.level);
        j["service"] = serviceName;
        j["logger"] = entry.logger;
        j["message"] = entry.message;
        if (!entry.fields.empty()) j["fields"] = entry.fields;
        if (!entry.traceId.empty()) j["trace_id"] = entry.traceId;
        if (!entry.spanId.empty()) j["span_id"] = entry.spanId;
        output = j.dump();
    } else {
        std::ostringstream oss;
        oss << entry.timestamp << " [" << levelToString(entry.level) << "] "
            << entry.logger << ": " << entry.message;
        if (!entry.fields.empty()) {
            oss << " | " << entry.fields.dump();
        }
        if (!entry.traceId.empty()) {
            oss << " | trace=" << entry.traceId;
        }
        output = oss.str();
    }

    // Console output
    std::cout << output << std::endl;

    // File output
    if (fileStream.is_open()) {
        std::lock_guard<std::mutex> lock(fileMutex);
        fileStream << output << std::endl;
        fileStream.flush();
    }
}

void StructuredLogger::log(LogLevel level, const std::string& logger, const std::string& message, const json& fields) {
    if (level < minLevel) return;

    LogEntry entry;
    entry.timestamp = currentTimestamp();
    entry.level = level;
    entry.logger = logger;
    entry.message = message;
    entry.fields = fields;
    entry.traceId = generateTraceId();
    entry.spanId = generateSpanId();

    writeEntry(entry);
}

void StructuredLogger::trace(const std::string& logger, const std::string& message, const json& fields) {
    log(LogLevel::TRACE, logger, message, fields);
}
void StructuredLogger::debug(const std::string& logger, const std::string& message, const json& fields) {
    log(LogLevel::DEBUG, logger, message, fields);
}
void StructuredLogger::info(const std::string& logger, const std::string& message, const json& fields) {
    log(LogLevel::INFO, logger, message, fields);
}
void StructuredLogger::warn(const std::string& logger, const std::string& message, const json& fields) {
    log(LogLevel::WARN, logger, message, fields);
}
void StructuredLogger::err(const std::string& logger, const std::string& message, const json& fields) {
    log(LogLevel::ERR, logger, message, fields);
}
void StructuredLogger::fatal(const std::string& logger, const std::string& message, const json& fields) {
    log(LogLevel::FATAL_, logger, message, fields);
}

void StructuredLogger::logRequest(const std::string& method, const std::string& path, int statusCode,
                                  long latencyMs, const std::string& traceId, const json& extra) {
    json fields = {
        {"http_method", method},
        {"http_path", path},
        {"http_status", statusCode},
        {"latency_ms", latencyMs}
    };
    for (auto& [k, v] : extra.items()) fields[k] = v;

    LogLevel level = (statusCode >= 500) ? LogLevel::ERR :
                     (statusCode >= 400) ? LogLevel::WARN : LogLevel::INFO;

    LogEntry entry;
    entry.timestamp = currentTimestamp();
    entry.level = level;
    entry.logger = "http";
    entry.message = method + " " + path + " " + std::to_string(statusCode);
    entry.fields = fields;
    entry.traceId = traceId.empty() ? generateTraceId() : traceId;
    entry.spanId = generateSpanId();

    writeEntry(entry);
}

void StructuredLogger::logAudit(int userId, const std::string& action, const std::string& entityType,
                                int entityId, const std::string& details, const std::string& traceId) {
    json fields = {
        {"user_id", userId},
        {"action", action},
        {"entity_type", entityType},
        {"entity_id", entityId},
        {"details", details}
    };

    LogEntry entry;
    entry.timestamp = currentTimestamp();
    entry.level = LogLevel::INFO;
    entry.logger = "audit";
    entry.message = "Audit: " + action + " " + entityType + " " + std::to_string(entityId);
    entry.fields = fields;
    entry.traceId = traceId.empty() ? generateTraceId() : traceId;
    entry.spanId = generateSpanId();

    writeEntry(entry);
}

// Global logger singleton
StructuredLogger& getLogger() {
    static StructuredLogger logger("medifind-backend", LogLevel::INFO, true, "");
    return logger;
}
