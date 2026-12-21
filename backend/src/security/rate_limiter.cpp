#include "security/rate_limiter.h"
#include <algorithm>
#include <iostream>

void RateLimiter::cleanupIfNeeded() {
    auto now = std::chrono::steady_clock::now();
    if (now - lastCleanup < CLEANUP_INTERVAL) return;

    std::lock_guard<std::mutex> lock(bucketsMutex);
    auto windowStart = now - config.window;

    for (auto& [bucketKey, bucket] : buckets) {
        std::lock_guard<std::mutex> bucketLock(bucket.mutex);
        for (auto it = bucket.windows.begin(); it != bucket.windows.end();) {
            if (it->second.timestamp < windowStart) {
                it = bucket.windows.erase(it);
            } else {
                ++it;
            }
        }
    }
    lastCleanup = now;
}

RateLimitResult RateLimiter::check(const std::string& identifier) {
    cleanupIfNeeded();

    std::string fullKey = config.keyPrefix + identifier;
    std::cout << "[DEBUG] RateLimiter check: prefix='" << config.keyPrefix 
              << "', maxRequests=" << config.maxRequests 
              << ", window=" << config.window.count() << "s"
              << ", identifier='" << identifier << "'"
              << ", fullKey='" << fullKey << "'" << std::endl;
    auto now = std::chrono::steady_clock::now();
    auto windowStart = now - config.window;

    std::lock_guard<std::mutex> lock(bucketsMutex);
    auto& bucket = buckets[fullKey];
    std::lock_guard<std::mutex> bucketLock(bucket.mutex);

    // Remove expired windows
    for (auto it = bucket.windows.begin(); it != bucket.windows.end();) {
        if (it->second.timestamp < windowStart) {
            it = bucket.windows.erase(it);
        } else {
            ++it;
        }
    }

    // Count requests in current window
    int totalRequests = 0;
    for (const auto& [_, entry] : bucket.windows) {
        totalRequests += entry.count;
    }

    RateLimitResult result;
    result.allowed = totalRequests < config.maxRequests;
    result.remaining = std::max(0, config.maxRequests - totalRequests);

    if (result.allowed) {
        // Add current request
        auto timeKey = std::to_string(std::chrono::duration_cast<std::chrono::seconds>(
            now.time_since_epoch()).count());
        bucket.windows[timeKey] = {now, 1};
    }

    // Calculate reset time
    auto oldestEntry = bucket.windows.begin();
    if (oldestEntry != bucket.windows.end()) {
        auto resetTime = oldestEntry->second.timestamp + config.window;
        auto resetSeconds = std::chrono::duration_cast<std::chrono::seconds>(resetTime - now).count();
        result.resetSeconds = std::max(0, static_cast<int>(resetSeconds));
        result.retryAfter = std::to_string(result.resetSeconds);
    } else {
        result.resetSeconds = config.window.count();
        result.retryAfter = std::to_string(config.window.count());
    }

    return result;
}

RateLimitResult RateLimiter::peek(const std::string& identifier) const {
    std::string fullKey = config.keyPrefix + identifier;
    auto now = std::chrono::steady_clock::now();
    auto windowStart = now - config.window;

    std::lock_guard<std::mutex> lock(bucketsMutex);
    auto bucketIt = buckets.find(fullKey);
    if (bucketIt == buckets.end()) {
        return {true, config.maxRequests, static_cast<int>(config.window.count()), std::to_string(config.window.count())};
    }

    const auto& bucket = bucketIt->second;
    std::lock_guard<std::mutex> bucketLock(bucket.mutex);

    int totalRequests = 0;
    for (const auto& [_, entry] : bucket.windows) {
        if (entry.timestamp >= windowStart) {
            totalRequests += entry.count;
        }
    }

    RateLimitResult result;
    result.allowed = totalRequests < config.maxRequests;
    result.remaining = std::max(0, config.maxRequests - totalRequests);
    result.resetSeconds = static_cast<int>(config.window.count());
    result.retryAfter = std::to_string(config.window.count());

    return result;
}

void RateLimiter::reset(const std::string& identifier) {
    std::string fullKey = config.keyPrefix + identifier;
    std::lock_guard<std::mutex> lock(bucketsMutex);
    buckets.erase(fullKey);
}

void RateLimiter::cleanup() {
    std::lock_guard<std::mutex> lock(bucketsMutex);
    auto now = std::chrono::steady_clock::now();
    auto windowStart = now - config.window;

    for (auto& [bucketKey, bucket] : buckets) {
        std::lock_guard<std::mutex> bucketLock(bucket.mutex);
        for (auto it = bucket.windows.begin(); it != bucket.windows.end();) {
            if (it->second.timestamp < windowStart) {
                it = bucket.windows.erase(it);
            } else {
                ++it;
            }
        }
    }
}
