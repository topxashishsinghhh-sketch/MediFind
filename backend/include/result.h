#pragma once
#include <string>
#include <optional>
#include <variant>
#include <functional>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Error codes for the application
enum class ErrorCode {
    // Validation errors (400)
    ValidationFailed,
    InvalidInput,
    MissingField,
    InvalidFormat,
    
    // Authentication/Authorization (401/403)
    Unauthorized,
    InvalidToken,
    TokenExpired,
    InsufficientPermissions,
    AccountLocked,
    
    // Not found (404)
    NotFound,
    UserNotFound,
    ProductNotFound,
    OrderNotFound,
    BatchNotFound,
    
    // Conflict (409)
    Conflict,
    DuplicateEntry,
    EmailAlreadyExists,
    ProductExists,
    
    // Business logic errors (422)
    InsufficientStock,
    PrescriptionRequired,
    PrescriptionPending,
    PrescriptionRejected,
    InvalidPrescription,
    OrderNotCancellable,
    OrderNotPayable,
    InvalidOrderStatus,
    
    // Rate limiting (429)
    RateLimited,
    
    // Server errors (500)
    InternalError,
    DatabaseError,
    SerializationError,
    ExternalServiceError,
    ConfigurationError,
    
    // File operations
    FileNotFound,
    FileTooLarge,
    InvalidFileType,
    UploadFailed,
    
    // Inventory specific
    BatchExpired,
    BatchBlocked,
    AllocationFailed,
    
    // Generic
    Unknown
};

struct AppError {
    ErrorCode code;
    std::string message;
    std::string field;           // For validation errors
    json details;                // Additional context
    std::string traceId;         // For correlation
    
    AppError(ErrorCode c, const std::string& msg) : code(c), message(msg) {}
    AppError(ErrorCode c, const std::string& msg, const std::string& f) : code(c), message(msg), field(f) {}
    AppError(ErrorCode c, const std::string& msg, const json& d) : code(c), message(msg), details(d) {}
    
    // HTTP status code mapping
    int httpStatus() const {
        switch (code) {
            case ErrorCode::ValidationFailed:
            case ErrorCode::InvalidInput:
            case ErrorCode::MissingField:
            case ErrorCode::InvalidFormat:
                return 400;
            case ErrorCode::Unauthorized:
            case ErrorCode::InvalidToken:
            case ErrorCode::TokenExpired:
                return 401;
            case ErrorCode::InsufficientPermissions:
                return 403;
            case ErrorCode::NotFound:
            case ErrorCode::UserNotFound:
            case ErrorCode::ProductNotFound:
            case ErrorCode::OrderNotFound:
            case ErrorCode::BatchNotFound:
                return 404;
            case ErrorCode::Conflict:
            case ErrorCode::DuplicateEntry:
            case ErrorCode::EmailAlreadyExists:
            case ErrorCode::ProductExists:
                return 409;
            case ErrorCode::InsufficientStock:
            case ErrorCode::PrescriptionRequired:
            case ErrorCode::PrescriptionPending:
            case ErrorCode::PrescriptionRejected:
            case ErrorCode::InvalidPrescription:
            case ErrorCode::OrderNotCancellable:
            case ErrorCode::OrderNotPayable:
            case ErrorCode::InvalidOrderStatus:
                return 422;
            case ErrorCode::RateLimited:
                return 429;
            default:
                return 500;
        }
    }
    
    json toJson() const {
        json j;
        j["error"] = message;
        j["code"] = static_cast<int>(code);
        if (!field.empty()) j["field"] = field;
        if (!details.empty()) j["details"] = details;
        if (!traceId.empty()) j["traceId"] = traceId;
        return j;
    }
    
    static AppError validation(const std::string& msg, const std::string& field = "") {
        return AppError(ErrorCode::ValidationFailed, msg, field);
    }
    
    static AppError notFound(const std::string& resource, const std::string& id = "") {
        std::string msg = resource + " not found";
        if (!id.empty()) msg += ": " + id;
        return AppError(ErrorCode::NotFound, msg);
    }
    
    static AppError conflict(const std::string& msg) {
        return AppError(ErrorCode::Conflict, msg);
    }
    
    static AppError unauthorized(const std::string& msg = "Authentication required") {
        return AppError(ErrorCode::Unauthorized, msg);
    }
    
    static AppError forbidden(const std::string& msg = "Insufficient permissions") {
        return AppError(ErrorCode::InsufficientPermissions, msg);
    }
    
    static AppError internal(const std::string& msg = "Internal server error") {
        return AppError(ErrorCode::InternalError, msg);
    }
    
    static AppError rateLimited(int retryAfter) {
        return AppError(ErrorCode::RateLimited, "Rate limit exceeded", json{{"retryAfter", retryAfter}});
    }
};

// Result monad: Either Error or Value
template<typename T>
class Result {
private:
    std::variant<AppError, T> value;
    
    Result(const AppError& err) : value(err) {}
    Result(const T& val) : value(val) {}
    Result(T&& val) : value(std::move(val)) {}

public:
    // Factory methods
    static Result<T> Ok(const T& value) { return Result<T>(value); }
    static Result<T> Ok(T&& value) { return Result<T>(std::move(value)); }
    static Result<T> Err(const AppError& error) { return Result<T>(error); }
    static Result<T> Err(AppError&& error) { return Result<T>(std::move(error)); }
    
    // Check state
    bool isOk() const { return std::holds_alternative<T>(value); }
    bool isErr() const { return std::holds_alternative<AppError>(value); }
    
    // Unwrap (throws if error)
    T& unwrap() {
        if (isErr()) throw std::runtime_error(std::get<AppError>(value).message);
        return std::get<T>(value);
    }
    
    const T& unwrap() const {
        if (isErr()) throw std::runtime_error(std::get<AppError>(value).message);
        return std::get<T>(value);
    }
    
    T unwrapOr(const T& defaultValue) const {
        return isOk() ? std::get<T>(value) : defaultValue;
    }
    
    // Error access
    const AppError& error() const {
        if (isOk()) throw std::runtime_error("No error in Ok result");
        return std::get<AppError>(value);
    }
    
    // Map: transform value if Ok
    template<typename F>
    auto map(F&& func) -> Result<decltype(func(std::declval<T>()))> {
        using U = decltype(func(std::declval<T>()));
        if (isErr()) return Result<U>::Err(error());
        return Result<U>::Ok(func(std::get<T>(value)));
    }
    
    // Map error: transform error if Err
    template<typename F>
    Result<T> mapErr(F&& func) {
        if (isOk()) return *this;
        return Result<T>::Err(func(error()));
    }
    
    // AndThen: chain operations that return Result
    template<typename F>
    auto andThen(F&& func) -> decltype(func(std::declval<T>())) {
        using U = decltype(func(std::declval<T>()));
        if (isErr()) return Result<U>::Err(error());
        return func(std::get<T>(value));
    }
    
    // OrElse: provide fallback Result
    Result<T> orElse(Result<T> fallback) {
        return isOk() ? *this : fallback;
    }
    
    // Match: pattern matching for exhaustive handling
    template<typename OkFn, typename ErrFn>
    auto match(OkFn&& onOk, ErrFn&& onErr) -> decltype(onOk(std::declval<T>())) {
        if (isOk()) return onOk(std::get<T>(value));
        return onErr(std::get<AppError>(value));
    }
    
    // Convert to JSON response (for HTTP handlers)
    crow::response toResponse() const {
        if (isOk()) {
            // For Ok, caller should handle serialization
            return crow::response(200, "{}");
        }
        const auto& err = error();
        return crow::response(err.httpStatus(), err.toJson().dump());
    }
};

// Specialization for void (operations that only succeed/fail)
template<>
class Result<void> {
private:
    std::optional<AppError> error_;
    
    Result(const AppError& err) : error_(err) {}
    Result() : error_(std::nullopt) {}

public:
    static Result<void> Ok() { return Result<void>(); }
    static Result<void> Err(const AppError& error) { return Result<void>(error); }
    static Result<void> Err(AppError&& error) { return Result<void>(std::move(error)); }
    
    bool isOk() const { return !error_.has_value(); }
    bool isErr() const { return error_.has_value(); }
    
    void unwrap() const {
        if (isErr()) throw std::runtime_error(error_->message);
    }
    
    const AppError& error() const {
        if (isOk()) throw std::runtime_error("No error in Ok result");
        return *error_;
    }
    
    template<typename F>
    auto andThen(F&& func) -> decltype(func()) {
        using U = decltype(func());
        if (isErr()) return Result<U>::Err(error());
        return func();
    }
    
    Result<void> orElse(Result<void> fallback) {
        return isOk() ? *this : fallback;
    }
    
    template<typename OkFn, typename ErrFn>
    void match(OkFn&& onOk, ErrFn&& onErr) {
        if (isOk()) onOk();
        else onErr(*error_);
    }
    
    crow::response toResponse() const {
        if (isOk()) return crow::response(204);
        return crow::response(error()->httpStatus(), error()->toJson().dump());
    }
};

// Helper macros for cleaner error returns
#define TRY_RESULT(expr) \
    ({ \
        auto&& _result = (expr); \
        if (_result.isErr()) return _result; \
        std::move(_result).unwrap(); \
    })

#define TRY_VOID(expr) \
    ({ \
        auto&& _result = (expr); \
        if (_result.isErr()) return _result; \
    })
