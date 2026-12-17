#pragma once
#include "user.h"
#include "repositories/repository_interfaces.h"
#include "password_hasher.h"
#include <map>
#include <mutex>
#include <optional>
#include <string>

struct AuthResult {
    bool success = false;
    std::string token;
    User user;
    std::string error;
};

class AuthService {
private:
    IUserRepository& userRepo;
    ISessionRepository* sessionRepo;
    std::map<std::string, User> tokens; // fallback cache when sessionRepo is null
    mutable std::mutex tokenMutex;

    std::string generateToken();
    static std::string currentTimeIso();

public:
    explicit AuthService(IUserRepository& repo, ISessionRepository* sessRepo = nullptr);

    AuthResult registerUser(const std::string& email, const std::string& password,
                            const std::string& fullName, const std::string& phone,
                            UserRole role = UserRole::Customer);

    AuthResult login(const std::string& email, const std::string& password);
    std::optional<User> validateToken(const std::string& token);
    void logout(const std::string& token);

    bool isAdmin(const User& user) const;
    bool isEmployee(const User& user) const;
    bool isCustomer(const User& user) const;
};
