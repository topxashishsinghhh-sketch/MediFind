#pragma once
#include <string>
#include <unordered_map>
#include <mutex>
#include <chrono>
#include <optional>

// Sliding window rate limiter with per-IP and per-user buckets
// Thread-safe, memory-efficient with automatic cleanup

struct RateLimitConfig {
    int maxRequests;
    std::chrono::seconds window;
    std::string keyPrefix;  // e.g., "auth:", "api:", "search:"

    RateLimitConfig(int max, std::chrono::seconds win, const std::string& prefix = "")
        : maxRequests(max), window(win), keyPrefix(prefix) {}
};

struct RateLimitResult {
    bool allowed;
    int remaining;
    int resetSeconds;
    std::string retryAfter;  // HTTP header value
};

class RateLimiter {
private:
    struct WindowEntry {
        std::chrono::steady_clock::time_point timestamp;
        int count;
    };

    struct Bucket {
        std::unordered_map<std::string, WindowEntry> windows;
        mutable std::mutex mutex;
    };

    std::unordered_map<std::string, Bucket> buckets;
    mutable std::mutex bucketsMutex;
    RateLimitConfig config;

    // Cleanup old entries periodically
    std::chrono::steady_clock::time_point lastCleanup;
    static constexpr auto CLEANUP_INTERVAL = std::chrono::minutes(5);

    void cleanupIfNeeded();

public:
    explicit RateLimiter(const RateLimitConfig& cfg) : config(cfg), lastCleanup(std::chrono::steady_clock::now()) {}

    // Get max requests for headers
    int getMaxRequests() const { return config.maxRequests; }

    // Check and consume a rate limit slot
    RateLimitResult check(const std::string& identifier);

    // Get current usage without consuming
    RateLimitResult peek(const std::string& identifier) const;

    // Reset a specific identifier (e.g., on successful auth)
    void reset(const std::string& identifier);

    // Global cleanup
    void cleanup();
};

// Predefined rate limit configs
namespace RateLimitPresets {
    inline const RateLimitConfig AUTH_LOGIN{5, std::chrono::minutes(15), "auth:login:"};
    inline const RateLimitConfig AUTH_REGISTER{3, std::chrono::minutes(15), "auth:register:"};
    inline const RateLimitConfig AUTH_REFRESH{10, std::chrono::minutes(15), "auth:refresh:"};
    inline const RateLimitConfig API_GENERAL{100, std::chrono::minutes(1), "api:"};
    inline const RateLimitConfig API_SEARCH{30, std::chrono::minutes(1), "api:search:"};
    inline const RateLimitConfig API_ORDERS{20, std::chrono::minutes(1), "api:orders:"};
}
