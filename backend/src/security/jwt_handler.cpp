#include "security/jwt_handler.h"
#include <openssl/hmac.h>
#include <openssl/sha.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/buffer.h>
#include <random>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <ctime>

JWTHandler::JWTHandler(const std::string& secret, const std::string& iss,
                       int accessTTL, int refreshTTL)
    : secretKey(secret), issuer(iss),
      accessTokenTTLSeconds(accessTTL), refreshTokenTTLSeconds(refreshTTL) {}

std::string JWTHandler::base64UrlEncode(const std::string& input) {
    BIO* b64 = BIO_new(BIO_f_base64());
    BIO* bmem = BIO_new(BIO_s_mem());
    b64 = BIO_push(b64, bmem);
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    BIO_write(b64, input.data(), static_cast<int>(input.size()));
    BIO_flush(b64);
    BUF_MEM* bptr;
    BIO_get_mem_ptr(b64, &bptr);
    std::string result(bptr->data, bptr->length);
    BIO_free_all(b64);

    // Convert to base64url: replace + with -, / with _, remove =
    for (char& c : result) {
        if (c == '+') c = '-';
        else if (c == '/') c = '_';
    }
    result.erase(std::remove(result.begin(), result.end(), '='), result.end());
    return result;
}

std::string JWTHandler::base64UrlDecode(const std::string& input) {
    std::string base64 = input;
    for (char& c : base64) {
        if (c == '-') c = '+';
        else if (c == '_') c = '/';
    }
    // Add padding
    while (base64.size() % 4 != 0) base64 += '=';

    BIO* b64 = BIO_new(BIO_f_base64());
    BIO* bmem = BIO_new_mem_buf(base64.data(), static_cast<int>(base64.size()));
    bmem = BIO_push(b64, bmem);
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);

    std::string result;
    char buffer[1024];
    int len;
    while ((len = BIO_read(bmem, buffer, sizeof(buffer))) > 0) {
        result.append(buffer, len);
    }
    BIO_free_all(bmem);
    return result;
}

std::string JWTHandler::hmacSha256(const std::string& key, const std::string& data) {
    unsigned char* digest = HMAC(EVP_sha256(), key.data(), static_cast<int>(key.size()),
                                  reinterpret_cast<const unsigned char*>(data.data()), data.size(),
                                  nullptr, nullptr);
    std::string result(reinterpret_cast<char*>(digest), 32);
    return result;
}

std::string JWTHandler::createAccessToken(const std::string& userId, const std::string& email, const std::string& role) {
    auto now = std::chrono::system_clock::now();
    auto nowSec = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();

    // Generate JTI for revocation support
    unsigned char jtiBytes[16];
    RAND_bytes(jtiBytes, 16);
    std::ostringstream jtiOss;
    jtiOss << std::hex << std::setfill('0');
    for (int i = 0; i < 16; ++i) jtiOss << std::setw(2) << static_cast<int>(jtiBytes[i]);

    json header = {{"alg", "HS256"}, {"typ", "JWT"}};
    json payload = {
        {"sub", userId},
        {"email", email},
        {"role", role},
        {"jti", jtiOss.str()},
        {"iat", nowSec},
        {"exp", nowSec + accessTokenTTLSeconds},
        {"type", "access"},
        {"iss", issuer}
    };

    std::string headerB64 = base64UrlEncode(header.dump());
    std::string payloadB64 = base64UrlEncode(payload.dump());
    std::string signingInput = headerB64 + "." + payloadB64;
    std::string signature = base64UrlEncode(hmacSha256(secretKey, signingInput));

    return signingInput + "." + signature;
}

std::string JWTHandler::createRefreshToken(const std::string& userId, const std::string& email, const std::string& role) {
    auto now = std::chrono::system_clock::now();
    auto nowSec = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();

    unsigned char jtiBytes[16];
    RAND_bytes(jtiBytes, 16);
    std::ostringstream jtiOss;
    jtiOss << std::hex << std::setfill('0');
    for (int i = 0; i < 16; ++i) jtiOss << std::setw(2) << static_cast<int>(jtiBytes[i]);

    json header = {{"alg", "HS256"}, {"typ", "JWT"}};
    json payload = {
        {"sub", userId},
        {"email", email},
        {"role", role},
        {"jti", jtiOss.str()},
        {"iat", nowSec},
        {"exp", nowSec + refreshTokenTTLSeconds},
        {"type", "refresh"},
        {"iss", issuer}
    };

    std::string headerB64 = base64UrlEncode(header.dump());
    std::string payloadB64 = base64UrlEncode(payload.dump());
    std::string signingInput = headerB64 + "." + payloadB64;
    std::string signature = base64UrlEncode(hmacSha256(secretKey, signingInput));

    return signingInput + "." + signature;
}

std::pair<std::string, std::string> JWTHandler::createTokenPair(const std::string& userId, const std::string& email, const std::string& role) {
    return {createAccessToken(userId, email, role), createRefreshToken(userId, email, role)};
}

std::optional<JWTPayload> JWTHandler::verifyToken(const std::string& token, const std::string& expectedType) {
    // Split token into parts
    size_t firstDot = token.find('.');
    size_t secondDot = token.find('.', firstDot + 1);
    if (firstDot == std::string::npos || secondDot == std::string::npos) {
        return std::nullopt;
    }

    std::string headerB64 = token.substr(0, firstDot);
    std::string payloadB64 = token.substr(firstDot + 1, secondDot - firstDot - 1);
    std::string signatureB64 = token.substr(secondDot + 1);

    std::string signingInput = headerB64 + "." + payloadB64;
    std::string expectedSig = base64UrlEncode(hmacSha256(secretKey, signingInput));

    // Constant-time comparison
    if (expectedSig.size() != signatureB64.size()) return std::nullopt;
    int diff = 0;
    for (size_t i = 0; i < expectedSig.size(); ++i) {
        diff |= expectedSig[i] ^ signatureB64[i];
    }
    if (diff != 0) return std::nullopt;

    // Decode payload
    std::string payloadJson;
    try {
        payloadJson = base64UrlDecode(payloadB64);
    } catch (...) {
        return std::nullopt;
    }

    json payload;
    try {
        payload = json::parse(payloadJson);
    } catch (...) {
        return std::nullopt;
    }

    // Validate required claims
    if (!payload.contains("sub") || !payload.contains("exp") || !payload.contains("iat")) {
        return std::nullopt;
    }

    // Check issuer
    if (payload.contains("iss") && payload["iss"] != issuer) {
        return std::nullopt;
    }

    // Check token type if expected
    if (!expectedType.empty() && payload.contains("type") && payload["type"] != expectedType) {
        return std::nullopt;
    }

    JWTPayload result;
    result.sub = payload["sub"];
    result.email = payload.value("email", "");
    result.role = payload.value("role", "customer");
    result.jti = payload.value("jti", "");
    result.iat = payload["iat"];
    result.exp = payload["exp"];
    result.type = payload.value("type", "access");

    return result;
}

bool JWTHandler::isTokenExpired(const JWTPayload& payload) const {
    auto now = std::chrono::system_clock::now();
    auto nowSec = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    return nowSec >= payload.exp;
}
