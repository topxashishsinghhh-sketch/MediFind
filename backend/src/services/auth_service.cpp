#include "auth_service.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <random>
#include <sstream>

AuthService::AuthService(IUserRepository& repo, ISessionRepository* sessRepo)
    : userRepo(repo), sessionRepo(sessRepo) {}

std::string AuthService::generateToken() {
    static std::mutex rngMutex;
    static std::mt19937_64 gen(std::random_device{}());
    std::uniform_int_distribution<int> dis(0, 15);
    std::ostringstream oss;
    oss << std::hex;
    std::lock_guard<std::mutex> lock(rngMutex);
    for (int i = 0; i < 48; ++i) oss << dis(gen);
    return oss.str();
}

std::string AuthService::currentTimeIso() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&timeT), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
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
    if (password.size() < 6) {
        result.error = "Password must be at least 6 characters.";
        return result;
    }
    if (userRepo.emailExists(email)) {
        result.error = "Email already registered.";
        return result;
    }

    User user;
    user.setId(0);
    user.email = email;
    user.passwordHash = PasswordHasher::hash(password);
    user.role = role;
    user.fullName = fullName;
    user.phone = phone;
    user.createdAt = currentTimeIso();

    int newId = userRepo.create(user);
    user.setId(newId);

    result.success = true;
    result.user = user;
    result.token = generateToken();
    {
        std::lock_guard<std::mutex> lock(tokenMutex);
        tokens[result.token] = user;
    }
    if (sessionRepo) {
        sessionRepo->saveSession(result.token, user.id(), user.createdAt);
    }
    return result;
}

AuthResult AuthService::login(const std::string& email, const std::string& password) {
    AuthResult result;
    result.success = false;

    auto optUser = userRepo.findByEmail(email);
    if (!optUser.has_value()) {
        result.error = "Invalid email or password.";
        return result;
    }
    User user = optUser.value();
    if (!PasswordHasher::verify(password, user.passwordHash)) {
        result.error = "Invalid email or password.";
        return result;
    }

    result.success = true;
    result.user = user;
    result.token = generateToken();
    {
        std::lock_guard<std::mutex> lock(tokenMutex);
        tokens[result.token] = user;
    }
    if (sessionRepo) {
        sessionRepo->saveSession(result.token, user.id(), currentTimeIso());
    }
    return result;
}

std::optional<User> AuthService::validateToken(const std::string& token) {
    if (token.empty()) return std::nullopt;
    {
        std::lock_guard<std::mutex> lock(tokenMutex);
        auto it = tokens.find(token);
        if (it != tokens.end()) return it->second;
    }
    if (sessionRepo) {
        auto userIdOpt = sessionRepo->findUserIdByToken(token);
        if (userIdOpt.has_value()) {
            auto userOpt = userRepo.findById(userIdOpt.value());
            if (userOpt.has_value()) {
                std::lock_guard<std::mutex> lock(tokenMutex);
                tokens[token] = userOpt.value();
                return userOpt;
            }
        }
    }
    return std::nullopt;
}

void AuthService::logout(const std::string& token) {
    {
        std::lock_guard<std::mutex> lock(tokenMutex);
        tokens.erase(token);
    }
    if (sessionRepo) {
        sessionRepo->deleteSession(token);
    }
}

bool AuthService::isAdmin(const User& user) const { return user.role == UserRole::Admin; }
bool AuthService::isEmployee(const User& user) const { return user.role == UserRole::Employee; }
bool AuthService::isCustomer(const User& user) const { return user.role == UserRole::Customer; }
