#pragma once
#include <string>
#include <optional>
#include <chrono>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct JWTPayload {
    std::string sub;           // user id
    std::string email;
    std::string role;          // customer, employee, admin
    std::string jti;           // token id for revocation
    int64_t iat;               // issued at
    int64_t exp;               // expires at
    std::string type;          // access, refresh
};

class JWTHandler {
private:
    std::string secretKey;
    std::string issuer;
    int accessTokenTTLSeconds;   // default 15 min
    int refreshTokenTTLSeconds;  // default 7 days

    static std::string base64UrlEncode(const std::string& input);
    static std::string base64UrlDecode(const std::string& input);
    static std::string hmacSha256(const std::string& key, const std::string& data);

public:
    JWTHandler(const std::string& secret, const std::string& iss = "medifind",
               int accessTTL = 900, int refreshTTL = 604800);

    std::string createAccessToken(const std::string& userId, const std::string& email, const std::string& role);
    std::string createRefreshToken(const std::string& userId, const std::string& email, const std::string& role);
    std::pair<std::string, std::string> createTokenPair(const std::string& userId, const std::string& email, const std::string& role);

    std::optional<JWTPayload> verifyToken(const std::string& token, const std::string& expectedType = "");
    bool isTokenExpired(const JWTPayload& payload) const;
};
