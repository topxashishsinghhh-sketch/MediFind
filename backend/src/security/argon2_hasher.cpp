#include "security/argon2_hasher.h"
#include <argon2.h>
#include <random>
#include <sstream>
#include <iomanip>
#include <cstring>

std::string Argon2Hasher::hash(const std::string& password) {
    // Generate cryptographically secure salt
    std::string salt(SALT_LENGTH, '\0');
    if (RAND_bytes(reinterpret_cast<unsigned char*>(salt.data()), SALT_LENGTH) != 1) {
        throw std::runtime_error("Failed to generate random salt");
    }

    std::string hash(HASH_LENGTH, '\0');
    char encoded[256];

    int result = argon2id_hash_encoded(
        TIME_COST,
        MEMORY_COST_KIB,
        PARALLELISM,
        password.data(), password.size(),
        salt.data(), salt.size(),
        hash.data(), hash.size(),
        encoded, sizeof(encoded),
        Argon2_type::Argon2_id,
        ARGON2_VERSION_NUMBER
    );

    if (result != ARGON2_OK) {
        throw std::runtime_error("Argon2 hashing failed: " + std::string(argon2_error_message(result)));
    }

    return std::string(encoded);
}

bool Argon2Hasher::verify(const std::string& password, const std::string& stored) {
    if (stored.empty() || stored.rfind("$argon2", 0) != 0) {
        return false;  // Not an Argon2 hash
    }

    int result = argon2id_verify(stored.c_str(), password.data(), password.size(), Argon2_type::Argon2_id);
    return result == ARGON2_OK;
}

bool Argon2Hasher::needsRehash(const std::string& stored) {
    if (stored.empty() || stored.rfind("$argon2", 0) != 0) {
        return true;  // Not Argon2, needs migration
    }

    // Parse PHC string: $argon2id$v=19$m=19456,t=2,p=1$salt$hash
    // Extract parameters
    size_t vPos = stored.find("v=");
    size_t mPos = stored.find("m=");
    size_t tPos = stored.find(",t=");
    size_t pPos = stored.find(",p=");

    if (vPos == std::string::npos || mPos == std::string::npos ||
        tPos == std::string::npos || pPos == std::string::npos) {
        return true;  // Malformed
    }

    // Parse memory cost
    size_t mEnd = stored.find(',', mPos);
    if (mEnd == std::string::npos) return true;
    uint32_t m = std::stoul(stored.substr(mPos + 2, mEnd - mPos - 2));

    // Parse time cost
    size_t tEnd = stored.find(',', tPos + 1);
    if (tEnd == std::string::npos) return true;
    uint32_t t = std::stoul(stored.substr(tPos + 3, tEnd - tPos - 3));

    // Parse parallelism
    size_t pEnd = stored.find('$', pPos + 1);
    if (pEnd == std::string::npos) return true;
    uint32_t p = std::stoul(stored.substr(pPos + 3, pEnd - pPos - 3));

    // Check against current recommended parameters
    return m != MEMORY_COST_KIB || t != TIME_COST || p != PARALLELISM;
}

std::optional<std::string> Argon2Hasher::upgradeHash(const std::string& password, const std::string& stored) {
    if (!needsRehash(stored)) {
        return std::nullopt;  // Already up to date
    }
    return hash(password);  // Rehash with current parameters
}
