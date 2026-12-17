#include "user_service.h"

UserService::UserService(IUserRepository& repo) : userRepo(repo) {}

std::optional<User> UserService::getUserById(int id) {
    return userRepo.findById(id);
}

std::vector<User> UserService::listUsers() {
    return userRepo.findAll();
}

std::vector<User> UserService::listByRole(UserRole role) {
    std::vector<User> result;
    for (auto& u : userRepo.findAll()) {
        if (u.role == role) result.push_back(u);
    }
    return result;
}

bool UserService::updateUser(int id, const std::string& fullName, const std::string& phone) {
    auto opt = userRepo.findById(id);
    if (!opt.has_value()) return false;
    User u = opt.value();
    u.fullName = fullName;
    u.phone = phone;
    return userRepo.update(id, u);
}

bool UserService::changeRole(int id, UserRole newRole) {
    auto opt = userRepo.findById(id);
    if (!opt.has_value()) return false;
    User u = opt.value();
    u.role = newRole;
    return userRepo.update(id, u);
}
