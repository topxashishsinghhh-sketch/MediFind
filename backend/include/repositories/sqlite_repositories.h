#pragma once
#include "repositories/repository_interfaces.h"
#include "repositories/sqlite_database.h"

class SqliteUserRepository : public IUserRepository {
private:
    SqliteDatabase& db;

public:
    explicit SqliteUserRepository(SqliteDatabase& database) : db(database) {}

    std::optional<User> findById(int id) override;
    std::optional<User> findByEmail(const std::string& email) override;
    bool emailExists(const std::string& email) override;
    std::vector<User> findAll() override;
    int create(User item) override;
    bool update(int id, const User& item) override;
    bool remove(int id) override;
};

class SqliteSessionRepository : public ISessionRepository {
private:
    SqliteDatabase& db;

public:
    explicit SqliteSessionRepository(SqliteDatabase& database) : db(database) {}

    void saveSession(const std::string& token, int userId, const std::string& createdAt) override;
    std::optional<int> findUserIdByToken(const std::string& token) override;
    void deleteSession(const std::string& token) override;
};

class SqliteProductRepository : public IProductRepository {
private:
    SqliteDatabase& db;

public:
    explicit SqliteProductRepository(SqliteDatabase& database) : db(database) {}

    std::optional<Product> findById(int id) override;
    std::vector<Product> findAll() override;
    std::vector<Product> findByCategory(ProductCategory category) override;
    std::vector<Product> findArchived() override;
    bool existsByNameAndBrand(const std::string& name, const std::string& brand) override;
    int create(Product item) override;
    bool update(int id, const Product& item) override;
    bool remove(int id) override;
};

class SqliteBatchRepository : public IBatchRepository {
private:
    SqliteDatabase& db;

public:
    explicit SqliteBatchRepository(SqliteDatabase& database) : db(database) {}

    std::optional<Batch> findById(int id) override;
    std::vector<Batch> findAll() override;
    std::vector<Batch> findByProduct(int productId) override;
    std::vector<Batch> findExpired() override;
    std::vector<Batch> findBlocked() override;
    std::vector<Batch> findLowStock(int threshold) override;
    int create(Batch item) override;
    bool updateBatch(int id, const Batch& batch) override;
    bool reserveStock(int batchId, int quantity) override;
    bool releaseStock(int batchId, int quantity) override;
    bool deductStock(int batchId, int quantity) override;
    bool restoreSoldStock(int batchId, int quantity) override;
};

class SqliteOrderRepository : public IOrderRepository {
private:
    SqliteDatabase& db;

public:
    explicit SqliteOrderRepository(SqliteDatabase& database) : db(database) {}

    std::optional<Order> findById(int id) override;
    std::vector<Order> findAll() override;
    std::vector<Order> findByCustomer(int customerId) override;
    std::vector<Order> findByStatus(const std::string& status) override;
    int create(Order item) override;
    bool update(int id, const Order& item) override;
};

class SqliteOrderItemRepository : public IOrderItemRepository {
private:
    SqliteDatabase& db;

public:
    explicit SqliteOrderItemRepository(SqliteDatabase& database) : db(database) {}

    std::vector<OrderItem> findByOrder(int orderId) override;
    int create(OrderItem item) override;
};

class SqliteAddressRepository : public IAddressRepository {
private:
    SqliteDatabase& db;

public:
    explicit SqliteAddressRepository(SqliteDatabase& database) : db(database) {}

    std::vector<Address> findByCustomer(int customerId) override;
    std::optional<Address> findById(int id) override;
    int create(Address addr) override;
    bool setDefault(int customerId, int addressId) override;
    bool remove(int id, int customerId) override;
};

class SqliteAuditRepository : public IAuditRepository {
private:
    SqliteDatabase& db;

public:
    explicit SqliteAuditRepository(SqliteDatabase& database) : db(database) {}

    int log(const AuditLog& entry) override;
    std::vector<AuditLog> findRecent(int limit = 50) override;
};

class SqlitePrescriptionRepository : public IPrescriptionRepository {
private:
    SqliteDatabase& db;
    std::vector<PrescriptionItem> loadItems(int prescriptionId);

public:
    explicit SqlitePrescriptionRepository(SqliteDatabase& database) : db(database) {}

    int create(Prescription rx) override;
    std::optional<Prescription> findById(int id) override;
    std::vector<Prescription> findByCustomer(int customerId) override;
    std::vector<Prescription> findAll(const std::string& statusFilter = "") override;
    bool updateReview(int id, const std::string& status, int reviewerId,
                      const std::string& reason, const std::string& reviewedAt) override;
};
