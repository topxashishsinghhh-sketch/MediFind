#pragma once
#include "user.h"
#include "repositories/repository_interfaces.h"
#include "password_hasher.h"
#include "security/jwt_handler.h"
#include <string>
#include <optional>
#include <unordered_set>
#include <mutex>

// Result of authentication
struct AuthResult {
    bool success;
    std::string accessToken;
    std::string refreshToken;
    User user;
    std::string error;
};

class AuthService {
private:
    IUserRepository& userRepo;
    JWTHandler jwtHandler;

    // Token revocation list (JTI of revoked tokens)
    std::unordered_set<std::string> revokedTokens;
    std::mutex revokedMutex;

    std::string currentTimeIso();

    bool isTokenRevoked(const std::string& jti);
    void revokeToken(const std::string& jti);

public:
    explicit AuthService(IUserRepository& repo, const JWTHandler& jwt);

    // Register a new user
    AuthResult registerUser(const std::string& email, const std::string& password,
                            const std::string& fullName, const std::string& phone,
                            UserRole role = UserRole::Customer);

    // Login: verify email + password, return token pair
    AuthResult login(const std::string& email, const std::string& password);

    // Refresh access token using refresh token
    AuthResult refreshToken(const std::string& refreshToken);

    // Validate an access token and return the associated user
    std::optional<User> validateToken(const std::string& token);

    // Validate a refresh token
    std::optional<User> validateRefreshToken(const std::string& token);

    // Logout: revoke tokens
    void logout(const std::string& accessToken, const std::string& refreshToken = "");

    // Revoke all tokens for a user (e.g., on password change)
    void revokeAllUserTokens(int userId);

    bool isAdmin(const User& user);
    bool isEmployee(const User& user);
    bool isCustomer(const User& user);
};
