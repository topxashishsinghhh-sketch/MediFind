#include "auth_service.h"
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <iostream>

AuthService::AuthService(IUserRepository& repo, const JWTHandler& jwt)
    : userRepo(repo), jwtHandler(jwt) {}

std::string AuthService::currentTimeIso() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&timeT), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

bool AuthService::isTokenRevoked(const std::string& jti) {
    std::lock_guard<std::mutex> lock(revokedMutex);
    return revokedTokens.find(jti) != revokedTokens.end();
}

void AuthService::revokeToken(const std::string& jti) {
    std::lock_guard<std::mutex> lock(revokedMutex);
    revokedTokens.insert(jti);
}

AuthResult AuthService::registerUser(const std::string& email, const std::string& password,
                                     const std::string& fullName, const std::string& phone,
                                     UserRole role) {
    AuthResult result;
    result.success = false;

    if (email.empty() || password.empty() || fullName.empty()) {
        result.error = "Email, password, and full name are required.";
        return result;
    }
    if (password.size() < 8) {
        result.error = "Password must be at least 8 characters.";
        return result;
    }
    // Basic password strength
    bool hasUpper = false, hasLower = false, hasDigit = false, hasSpecial = false;
    for (char c : password) {
        if (c >= 'A' && c <= 'Z') hasUpper = true;
        else if (c >= 'a' && c <= 'z') hasLower = true;
        else if (c >= '0' && c <= '9') hasDigit = true;
        else hasSpecial = true;
    }
    if (!hasUpper || !hasLower || !hasDigit || !hasSpecial) {
        result.error = "Password must contain uppercase, lowercase, digit, and special character.";
        return result;
    }

    if (userRepo.emailExists(email)) {
        result.error = "Email already registered.";
        return result;
    }

    // Hash password with PasswordHasher
    std::string hash = PasswordHasher::hash(password);

    User user;
    user.setId(0);
    user.email = email;
    user.passwordHash = hash;
    user.role = role;
    user.fullName = fullName;
    user.phone = phone;
    user.createdAt = currentTimeIso();

    int newId = userRepo.create(user);
    user.setId(newId);

    // Generate token pair
    auto [accessToken, refreshToken] = jwtHandler.createTokenPair(
        std::to_string(newId), email, role == UserRole::Admin ? "admin" :
        role == UserRole::Employee ? "employee" : "customer"
    );

    result.success = true;
    result.user = user;
    result.accessToken = accessToken;
    result.refreshToken = refreshToken;
    return result;
}

AuthResult AuthService::login(const std::string& email, const std::string& password) {
    AuthResult result;
    result.success = false;

    std::cout << "[DEBUG] Login attempt for email: " << email << std::endl;
    
    auto optUser = userRepo.findByEmail(email);
    if (!optUser.has_value()) {
        std::cout << "[DEBUG] User not found for email: " << email << std::endl;
        result.error = "Invalid email or password.";
        return result;
    }
    User user = optUser.value();
    std::cout << "[DEBUG] Found user: " << user.email << ", hash: " << user.passwordHash << std::endl;

    bool verifyResult = PasswordHasher::verify(password, user.passwordHash);
    std::cout << "[DEBUG] Password verify result: " << (verifyResult ? "true" : "false") << std::endl;
    if (!verifyResult) {
        result.error = "Invalid email or password.";
        return result;
    }

    // Check if hash needs upgrade (using PasswordHasher's built-in iteration increase)
    // PasswordHasher handles this internally with its DEFAULT_ITERATIONS

    // Generate token pair
    std::string roleStr = user.role == UserRole::Admin ? "admin" :
                          user.role == UserRole::Employee ? "employee" : "customer";
    auto [accessToken, refreshToken] = jwtHandler.createTokenPair(
        std::to_string(user.id()), email, roleStr
    );

    result.success = true;
    result.user = user;
    result.accessToken = accessToken;
    result.refreshToken = refreshToken;
    return result;
}

AuthResult AuthService::refreshToken(const std::string& refreshToken) {
    AuthResult result;
    result.success = false;

    auto payload = jwtHandler.verifyToken(refreshToken, "refresh");
    if (!payload.has_value()) {
        result.error = "Invalid or expired refresh token.";
        return result;
    }

    if (isTokenRevoked(payload->jti)) {
        result.error = "Token has been revoked.";
        return result;
    }

    // Get user to verify they still exist
    auto optUser = userRepo.findById(std::stoi(payload->sub));
    if (!optUser.has_value()) {
        result.error = "User not found.";
        return result;
    }

    User user = optUser.value();

    // Generate new token pair (rotate refresh token)
    auto [newAccess, newRefresh] = jwtHandler.createTokenPair(
        payload->sub, payload->email, payload->role
    );

    // Revoke old refresh token
    revokeToken(payload->jti);

    result.success = true;
    result.user = user;
    result.accessToken = newAccess;
    result.refreshToken = newRefresh;
    return result;
}

std::optional<User> AuthService::validateToken(const std::string& token) {
    auto payload = jwtHandler.verifyToken(token, "access");
    if (!payload.has_value()) return std::nullopt;

    if (isTokenRevoked(payload->jti)) return std::nullopt;

    if (jwtHandler.isTokenExpired(*payload)) return std::nullopt;

    auto optUser = userRepo.findById(std::stoi(payload->sub));
    return optUser;
}

std::optional<User> AuthService::validateRefreshToken(const std::string& token) {
    auto payload = jwtHandler.verifyToken(token, "refresh");
    if (!payload.has_value()) return std::nullopt;

    if (isTokenRevoked(payload->jti)) return std::nullopt;

    if (jwtHandler.isTokenExpired(*payload)) return std::nullopt;

    auto optUser = userRepo.findById(std::stoi(payload->sub));
    return optUser;
}

void AuthService::logout(const std::string& accessToken, const std::string& refreshToken) {
    if (!accessToken.empty()) {
        auto payload = jwtHandler.verifyToken(accessToken, "access");
        if (payload.has_value()) revokeToken(payload->jti);
    }
    if (!refreshToken.empty()) {
        auto payload = jwtHandler.verifyToken(refreshToken, "refresh");
        if (payload.has_value()) revokeToken(payload->jti);
    }
}

void AuthService::revokeAllUserTokens(int userId) {
    // In a production system, you'd store user_id in token and query by it
    // For now, this is a no-op since we only track by JTI
    // Could be extended with a user->JTI mapping
}

bool AuthService::isAdmin(const User& user) { return user.role == UserRole::Admin; }
bool AuthService::isEmployee(const User& user) { return user.role == UserRole::Employee; }
bool AuthService::isCustomer(const User& user) { return user.role == UserRole::Customer; }
