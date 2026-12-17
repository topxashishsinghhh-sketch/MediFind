#include "test_framework.h"
#include "repositories/user_repository.h"
#include "repositories/sqlite_database.h"
#include "repositories/sqlite_repositories.h"
#include <filesystem>

namespace fs = std::filesystem;

TEST(UserRepositoryCreateAndFind) {
    fs::path tmp = fs::temp_directory_path() / "medifind_test_users.csv";
    fs::remove(tmp);

    {
        UserRepository repo(tmp.string());
        User u;
        u.setId(0);
        u.email = "test@example.com";
        u.passwordHash = "hash123";
        u.role = UserRole::Customer;
        u.fullName = "Test User";
        u.phone = "+1234567890";
        u.createdAt = "2026-01-01T00:00:00Z";

        int id = repo.create(u);
        ASSERT_TRUE(id > 0);

        auto found = repo.findById(id);
        ASSERT_TRUE(found.has_value());
        ASSERT_EQ(std::string("test@example.com"), found.value().email);
        ASSERT_EQ(std::string("Test User"), found.value().fullName);
        ASSERT_EQ(static_cast<int>(UserRole::Customer), static_cast<int>(found.value().role));
    }

    {
        UserRepository repo(tmp.string());
        auto found = repo.findByEmail("test@example.com");
        ASSERT_TRUE(found.has_value());
        ASSERT_EQ(std::string("test@example.com"), found.value().email);
        ASSERT_TRUE(repo.emailExists("test@example.com"));
        ASSERT_FALSE(repo.emailExists("nonexistent@example.com"));
    }

    fs::remove(tmp);
}

TEST(UserRepositoryUpdate) {
    fs::path tmp = fs::temp_directory_path() / "medifind_test_users2.csv";
    fs::remove(tmp);

    {
        UserRepository repo(tmp.string());
        User u;
        u.email = "update@example.com";
        u.passwordHash = "hash";
        u.role = UserRole::Customer;
        u.fullName = "Original Name";
        u.phone = "111";
        u.createdAt = "2026-01-01T00:00:00Z";
        int id = repo.create(u);

        u.fullName = "Updated Name";
        u.phone = "222";
        ASSERT_TRUE(repo.update(id, u));

        auto found = repo.findById(id);
        ASSERT_TRUE(found.has_value());
        ASSERT_EQ(std::string("Updated Name"), found.value().fullName);
        ASSERT_EQ(std::string("222"), found.value().phone);
    }

    fs::remove(tmp);
}

TEST(UserRepositoryRemove) {
    fs::path tmp = fs::temp_directory_path() / "medifind_test_users3.csv";
    fs::remove(tmp);

    {
        UserRepository repo(tmp.string());
        User u;
        u.email = "remove@example.com";
        u.passwordHash = "hash";
        u.role = UserRole::Customer;
        u.fullName = "To Remove";
        u.phone = "333";
        u.createdAt = "2026-01-01T00:00:00Z";
        int id = repo.create(u);

        ASSERT_TRUE(repo.exists(id));
        ASSERT_TRUE(repo.remove(id));
        ASSERT_FALSE(repo.exists(id));
        ASSERT_FALSE(repo.findById(id).has_value());
    }

    fs::remove(tmp);
}

TEST(UserRepositoryFindAll) {
    fs::path tmp = fs::temp_directory_path() / "medifind_test_users4.csv";
    fs::remove(tmp);

    {
        UserRepository repo(tmp.string());
        for (int i = 0; i < 3; ++i) {
            User u;
            u.email = "user" + std::to_string(i) + "@example.com";
            u.passwordHash = "hash";
            u.role = UserRole::Customer;
            u.fullName = "User " + std::to_string(i);
            u.phone = std::to_string(i);
            u.createdAt = "2026-01-01T00:00:00Z";
            repo.create(u);
        }

        auto all = repo.findAll();
        ASSERT_EQ(3u, all.size());
    }

    fs::remove(tmp);
}

TEST(SqliteRepositoryCRUDAndConstraints) {
    SqliteDatabase db(":memory:");
    SqliteUserRepository userRepo(db);
    SqliteProductRepository prodRepo(db);
    SqliteBatchRepository batchRepo(db);

    User u;
    u.email = "sqlite@example.com";
    u.passwordHash = "pbkdf2_sha256$100$salt$hash";
    u.role = UserRole::Customer;
    u.fullName = "SQLite User";
    u.phone = "555-0100";
    u.createdAt = "2026-01-01T00:00:00Z";

    int uid = userRepo.create(u);
    ASSERT_TRUE(uid > 0);
    ASSERT_TRUE(userRepo.emailExists("sqlite@example.com"));
    ASSERT_EQ(std::string("SQLite User"), userRepo.findById(uid)->fullName);

    Product p;
    p.name = "Aspirin 75mg";
    p.brand = "CardioSafe";
    p.category = ProductCategory::Medicine;
    p.manufacturer = "CardioLabs";
    p.createdAt = "2026-01-01T00:00:00Z";
    int pid = prodRepo.create(p);
    ASSERT_TRUE(pid > 0);

    Batch b;
    b.productId = pid;
    b.manufacturingDate = "2025-01-01";
    b.expiryDate = "2027-05-01";
    b.purchasePrice = 1.5;
    b.sellingPrice = 3.5;
    b.physicalQuantity = 10;
    int bid = batchRepo.create(b);
    ASSERT_TRUE(bid > 0);

    // Reserve 6 succeeds, reserving another 5 fails due to stock check
    ASSERT_TRUE(batchRepo.reserveStock(bid, 6));
    ASSERT_FALSE(batchRepo.reserveStock(bid, 5));
    ASSERT_EQ(4, batchRepo.findById(bid)->availableStock());
}
