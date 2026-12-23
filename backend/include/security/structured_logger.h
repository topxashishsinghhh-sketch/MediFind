#pragma once
#include <string>
#include <memory>
#include <mutex>
#include <chrono>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <nlohmann/json.hpp>

// Undefine Windows macros that conflict with our enum
#ifdef ERROR
#undef ERROR
#endif
#ifdef FATAL
#undef FATAL
#endif

using json = nlohmann::json;

enum class LogLevel {
    TRACE = 0,
    DEBUG = 1,
    INFO = 2,
    WARN = 3,
    ERR = 4,
    FATAL_ = 5
};

struct LogEntry {
    std::string timestamp;
    LogLevel level;
    std::string logger;
    std::string message;
    json fields;
    std::string traceId;
    std::string spanId;
};

class StructuredLogger {
private:
    LogLevel minLevel;
    std::string serviceName;
    std::ofstream fileStream;
    std::mutex fileMutex;
    bool jsonOutput;
    std::string logFilePath;

    static std::string levelToString(LogLevel level);
    static std::string currentTimestamp();
    static std::string generateTraceId();
    static std::string generateSpanId();

    void writeEntry(const LogEntry& entry);

public:
    StructuredLogger(const std::string& service, LogLevel level = LogLevel::INFO,
                     bool jsonOutput = true, const std::string& filePath = "");

    ~StructuredLogger();

    void setLevel(LogLevel level) { minLevel = level; }

    // Core logging method (4 args)
    void log(LogLevel level, const std::string& logger, const std::string& message, const json& fields = {});

    // Core logging method (6 args) - for ContextLogger
    void log(LogLevel level, const std::string& logger, const std::string& message, 
             const json& fields, const std::string& traceId, const std::string& spanId);

    // Convenience methods
    void trace(const std::string& logger, const std::string& message, const json& fields = {});
    void debug(const std::string& logger, const std::string& message, const json& fields = {});
    void info(const std::string& logger, const std::string& message, const json& fields = {});
    void warn(const std::string& logger, const std::string& message, const json& fields = {});
    void err(const std::string& logger, const std::string& message, const json& fields = {});
    void fatal(const std::string& logger, const std::string& message, const json& fields = {});

    // Structured logging with context
    class ContextLogger {
    private:
        StructuredLogger& logger;
        std::string loggerName;
        json contextFields;
        std::string traceId;
        std::string spanId;

    public:
        ContextLogger(StructuredLogger& l, const std::string& name, const json& ctx = {},
                      const std::string& trace = "", const std::string& span = "")
            : logger(l), loggerName(name), contextFields(ctx), traceId(trace), spanId(span) {}

        ContextLogger withField(const std::string& key, const json& value) {
            contextFields[key] = value;
            return *this;
        }

        ContextLogger withFields(const json& fields) {
            for (auto& [k, v] : fields.items()) contextFields[k] = v;
            return *this;
        }

        void trace(const std::string& msg) { log(LogLevel::TRACE, msg); }
        void debug(const std::string& msg) { log(LogLevel::DEBUG, msg); }
        void info(const std::string& msg) { log(LogLevel::INFO, msg); }
        void warn(const std::string& msg) { log(LogLevel::WARN, msg); }
        void err(const std::string& msg) { log(LogLevel::ERR, msg); }
        void fatal(const std::string& msg) { log(LogLevel::FATAL_, msg); }

    private:
        void log(LogLevel level, const std::string& message) {
            logger.log(level, loggerName, message, contextFields, traceId, spanId);
        }
    };

    ContextLogger withContext(const std::string& loggerName, const json& fields = {},
                              const std::string& traceId = "", const std::string& spanId = "") {
        return ContextLogger(*this, loggerName, fields, traceId, spanId);
    }

    // HTTP request logging helper
    void logRequest(const std::string& method, const std::string& path, int statusCode,
                    long latencyMs, const std::string& traceId, const json& extra = {});

    // Audit logging helper
    void logAudit(int userId, const std::string& action, const std::string& entityType,
                  int entityId, const std::string& details, const std::string& traceId);

    // Public access to trace/span generation
    static std::string genTraceId() { return generateTraceId(); }
    static std::string genSpanId() { return generateSpanId(); }
};

// Global logger instance
StructuredLogger& getLogger();
