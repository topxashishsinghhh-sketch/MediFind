#pragma once
#include <string>
#include <optional>
#include <cstdint>

// Argon2id password hashing (RFC 9106)
// Requires linking with -largon2

class Argon2Hasher {
private:
    // OWASP recommended parameters (2024)
    static constexpr uint32_t MEMORY_COST_KIB = 19456;   // ~19 MB
    static constexpr uint32_t TIME_COST = 2;              // iterations
    static constexpr uint32_t PARALLELISM = 1;            // threads
    static constexpr uint32_t HASH_LENGTH = 32;           // bytes
    static constexpr uint32_t SALT_LENGTH = 16;           // bytes

public:
    // Hash a plaintext password. Returns PHC string format: $argon2id$v=19$m=19456,t=2,p=1$salt$hash
    static std::string hash(const std::string& password);

    // Verify a plaintext password against a stored PHC string.
    // Handles parameter upgrades automatically.
    static bool verify(const std::string& password, const std::string& stored);

    // Check if a stored hash needs rehashing (parameters outdated)
    static bool needsRehash(const std::string& stored);

    // Upgrade hash parameters on successful verification (call after verify())
    static std::optional<std::string> upgradeHash(const std::string& password, const std::string& stored);
};
