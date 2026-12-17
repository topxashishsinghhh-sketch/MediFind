#include "password_hasher.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <mutex>
#include <random>
#include <sstream>
#include <vector>

namespace {

constexpr uint32_t rotr(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32 - n));
}

std::array<uint8_t, 32> sha256(const uint8_t* data, size_t len) {
    static constexpr uint32_t K[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
    };

    uint32_t h[8] = {
        0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
        0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
    };

    uint64_t bitLen = static_cast<uint64_t>(len) * 8ULL;
    std::vector<uint8_t> padded(data, data + len);
    padded.push_back(0x80);
    while ((padded.size() % 64) != 56) {
        padded.push_back(0x00);
    }
    for (int i = 7; i >= 0; --i) {
        padded.push_back(static_cast<uint8_t>((bitLen >> (i * 8)) & 0xFF));
    }

    for (size_t offset = 0; offset < padded.size(); offset += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(padded[offset + i * 4]) << 24) |
                   (static_cast<uint32_t>(padded[offset + i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(padded[offset + i * 4 + 2]) << 8) |
                   (static_cast<uint32_t>(padded[offset + i * 4 + 3]));
        }
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }

        uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
        uint32_t e = h[4], f = h[5], g = h[6], hh = h[7];

        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t temp1 = hh + S1 + ch + K[i] + w[i];
            uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t temp2 = S0 + maj;

            hh = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }

        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    std::array<uint8_t, 32> out{};
    for (int i = 0; i < 8; ++i) {
        out[i * 4] = static_cast<uint8_t>((h[i] >> 24) & 0xFF);
        out[i * 4 + 1] = static_cast<uint8_t>((h[i] >> 16) & 0xFF);
        out[i * 4 + 2] = static_cast<uint8_t>((h[i] >> 8) & 0xFF);
        out[i * 4 + 3] = static_cast<uint8_t>(h[i] & 0xFF);
    }
    return out;
}

std::array<uint8_t, 32> hmacSha256(const uint8_t* key, size_t keyLen, const uint8_t* msg, size_t msgLen) {
    uint8_t kPad[64];
    std::memset(kPad, 0, sizeof(kPad));
    if (keyLen > 64) {
        auto hashedKey = sha256(key, keyLen);
        std::memcpy(kPad, hashedKey.data(), 32);
    } else if (keyLen > 0) {
        std::memcpy(kPad, key, keyLen);
    }

    std::vector<uint8_t> inner(64 + msgLen);
    std::vector<uint8_t> outer(64 + 32);
    for (size_t i = 0; i < 64; ++i) {
        inner[i] = kPad[i] ^ 0x36;
        outer[i] = kPad[i] ^ 0x5c;
    }
    if (msgLen > 0) {
        std::memcpy(inner.data() + 64, msg, msgLen);
    }
    auto innerHash = sha256(inner.data(), inner.size());
    std::memcpy(outer.data() + 64, innerHash.data(), 32);
    return sha256(outer.data(), outer.size());
}

std::array<uint8_t, 32> pbkdf2Sha256(const std::string& password, const std::string& salt, int iterations) {
    std::vector<uint8_t> saltBlock(salt.begin(), salt.end());
    // INT_32_BE(1) for first 32-byte block
    saltBlock.push_back(0x00);
    saltBlock.push_back(0x00);
    saltBlock.push_back(0x00);
    saltBlock.push_back(0x01);

    auto u = hmacSha256(
        reinterpret_cast<const uint8_t*>(password.data()), password.size(),
        saltBlock.data(), saltBlock.size());
    auto dk = u;

    for (int i = 1; i < iterations; ++i) {
        u = hmacSha256(
            reinterpret_cast<const uint8_t*>(password.data()), password.size(),
            u.data(), u.size());
        for (size_t j = 0; j < 32; ++j) {
            dk[j] ^= u[j];
        }
    }
    return dk;
}

} // namespace

std::string PasswordHasher::randomSalt(size_t bytes) {
    static std::mutex rngMutex;
    static std::mt19937_64 gen(std::random_device{}());
    std::uniform_int_distribution<int> dis(0, 255);

    std::vector<unsigned char> raw(bytes);
    {
        std::lock_guard<std::mutex> lock(rngMutex);
        for (size_t i = 0; i < bytes; ++i) {
            raw[i] = static_cast<unsigned char>(dis(gen));
        }
    }
    return hexEncode(raw.data(), raw.size());
}

std::string PasswordHasher::hexEncode(const unsigned char* data, size_t len) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (size_t i = 0; i < len; ++i) {
        oss << std::setw(2) << static_cast<int>(data[i]);
    }
    return oss.str();
}

bool PasswordHasher::constantTimeEquals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    }
    return diff == 0;
}

std::string PasswordHasher::hash(const std::string& password, int iterations) {
    if (iterations <= 0) iterations = DEFAULT_ITERATIONS;
    std::string salt = randomSalt(16);
    auto dk = pbkdf2Sha256(password, salt, iterations);
    return "pbkdf2_sha256$" + std::to_string(iterations) + "$" + salt + "$" + hexEncode(dk.data(), dk.size());
}

bool PasswordHasher::verify(const std::string& password, const std::string& stored) {
    // Format: pbkdf2_sha256$iterations$salt$hash
    size_t p1 = stored.find('$');
    if (p1 == std::string::npos) return false;
    size_t p2 = stored.find('$', p1 + 1);
    if (p2 == std::string::npos) return false;
    size_t p3 = stored.find('$', p2 + 1);
    if (p3 == std::string::npos) return false;

    std::string alg = stored.substr(0, p1);
    if (alg != "pbkdf2_sha256") return false;

    int iterations = 0;
    try {
        iterations = std::stoi(stored.substr(p1 + 1, p2 - p1 - 1));
    } catch (...) {
        return false;
    }
    if (iterations <= 0) return false;

    std::string salt = stored.substr(p2 + 1, p3 - p2 - 1);
    std::string expectedHex = stored.substr(p3 + 1);
    auto dk = pbkdf2Sha256(password, salt, iterations);
    std::string actualHex = hexEncode(dk.data(), dk.size());
    return constantTimeEquals(actualHex, expectedHex);
}
