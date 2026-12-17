#pragma once
#include <string>

// Cryptographic salted password hasher using PBKDF2-HMAC-SHA256 (zero external deps).
// Format: "pbkdf2_sha256$<iterations>$<salt_hex>$<hash_hex>"
class PasswordHasher {
private:
    static const int DEFAULT_ITERATIONS = 10000;

    static std::string randomSalt(size_t bytes = 16);
    static std::string hexEncode(const unsigned char* data, size_t len);
    static bool constantTimeEquals(const std::string& a, const std::string& b);

public:
    static std::string hash(const std::string& password, int iterations = DEFAULT_ITERATIONS);
    static bool verify(const std::string& password, const std::string& stored);
};
