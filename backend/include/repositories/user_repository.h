#pragma once
#include "user.h"
#include "repositories/csv_repository.h"
#include "repositories/repository_interfaces.h"
#include <string>

class UserRepository : public CsvRepository<User>, public IUserRepository {
public:
    explicit UserRepository(const std::string& filePath) : CsvRepository<User>(filePath) {}

    std::optional<User> findById(int id) override {
        return CsvRepository<User>::findById(id);
    }

    std::vector<User> findAll() override {
        return CsvRepository<User>::findAll();
    }

    int create(User item) override {
        return CsvRepository<User>::create(std::move(item));
    }

    bool update(int id, const User& item) override {
        return CsvRepository<User>::update(id, item);
    }

    bool remove(int id) override {
        return CsvRepository<User>::remove(id);
    }

    std::optional<User> findByEmail(const std::string& email) override {
        std::lock_guard<std::mutex> lock(mutex);
        for (auto& [id, user] : cache) {
            if (user.email == email) return user;
        }
        return std::nullopt;
    }

    bool emailExists(const std::string& email) override {
        return findByEmail(email).has_value();
    }
};
