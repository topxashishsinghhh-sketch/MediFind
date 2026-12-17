#pragma once
#include "user.h"
#include "repositories/repository_interfaces.h"
#include <optional>
#include <string>
#include <vector>

class UserService {
private:
    IUserRepository& userRepo;

public:
    explicit UserService(IUserRepository& repo);

    std::optional<User> getUserById(int id);
    std::vector<User> listUsers();
    std::vector<User> listByRole(UserRole role);
    bool updateUser(int id, const std::string& fullName, const std::string& phone);
    bool changeRole(int id, UserRole newRole);
};
