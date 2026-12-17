#pragma once
#include "user.h"
#include "product.h"
#include "shared.h"
#include <functional>
#include <optional>
#include <string>
#include <vector>

class ITransactionManager {
public:
    virtual ~ITransactionManager() = default;
    virtual void runInTransaction(const std::function<void()>& fn) = 0;
};

class IUserRepository {
public:
    virtual ~IUserRepository() = default;
    virtual std::optional<User> findById(int id) = 0;
    virtual std::optional<User> findByEmail(const std::string& email) = 0;
    virtual bool emailExists(const std::string& email) = 0;
    virtual std::vector<User> findAll() = 0;
    virtual int create(User item) = 0;
    virtual bool update(int id, const User& item) = 0;
    virtual bool remove(int id) = 0;
};

class ISessionRepository {
public:
    virtual ~ISessionRepository() = default;
    virtual void saveSession(const std::string& token, int userId, const std::string& createdAt) = 0;
    virtual std::optional<int> findUserIdByToken(const std::string& token) = 0;
    virtual void deleteSession(const std::string& token) = 0;
};

class IProductRepository {
public:
    virtual ~IProductRepository() = default;
    virtual std::optional<Product> findById(int id) = 0;
    virtual std::vector<Product> findAll() = 0;
    virtual std::vector<Product> findByCategory(ProductCategory category) = 0;
    virtual std::vector<Product> findArchived() = 0;
    virtual bool existsByNameAndBrand(const std::string& name, const std::string& brand) = 0;
    virtual int create(Product item) = 0;
    virtual bool update(int id, const Product& item) = 0;
    virtual bool remove(int id) = 0;
};

class IBatchRepository {
public:
    virtual ~IBatchRepository() = default;
    virtual std::optional<Batch> findById(int id) = 0;
    virtual std::vector<Batch> findAll() = 0;
    virtual std::vector<Batch> findByProduct(int productId) = 0;
    virtual std::vector<Batch> findExpired() = 0;
    virtual std::vector<Batch> findBlocked() = 0;
    virtual std::vector<Batch> findLowStock(int threshold) = 0;
    virtual int create(Batch item) = 0;
    virtual bool updateBatch(int id, const Batch& batch) = 0;
    virtual bool reserveStock(int batchId, int quantity) = 0;
    virtual bool releaseStock(int batchId, int quantity) = 0;
    virtual bool deductStock(int batchId, int quantity) = 0;
    virtual bool restoreSoldStock(int batchId, int quantity) = 0;
};

class IOrderRepository {
public:
    virtual ~IOrderRepository() = default;
    virtual std::optional<Order> findById(int id) = 0;
    virtual std::vector<Order> findAll() = 0;
    virtual std::vector<Order> findByCustomer(int customerId) = 0;
    virtual std::vector<Order> findByStatus(const std::string& status) = 0;
    virtual int create(Order item) = 0;
    virtual bool update(int id, const Order& item) = 0;
};

class IOrderItemRepository {
public:
    virtual ~IOrderItemRepository() = default;
    virtual std::vector<OrderItem> findByOrder(int orderId) = 0;
    virtual int create(OrderItem item) = 0;
};

class IAddressRepository {
public:
    virtual ~IAddressRepository() = default;
    virtual std::vector<Address> findByCustomer(int customerId) = 0;
    virtual std::optional<Address> findById(int id) = 0;
    virtual int create(Address addr) = 0;
    virtual bool setDefault(int customerId, int addressId) = 0;
    virtual bool remove(int id, int customerId) = 0;
};

class IAuditRepository {
public:
    virtual ~IAuditRepository() = default;
    virtual int log(const AuditLog& entry) = 0;
    virtual std::vector<AuditLog> findRecent(int limit = 50) = 0;
};

class IPrescriptionRepository {
public:
    virtual ~IPrescriptionRepository() = default;
    virtual int create(Prescription rx) = 0;
    virtual std::optional<Prescription> findById(int id) = 0;
    virtual std::vector<Prescription> findByCustomer(int customerId) = 0;
    virtual std::vector<Prescription> findAll(const std::string& statusFilter = "") = 0;
    virtual bool updateReview(int id, const std::string& status, int reviewerId,
                              const std::string& reason, const std::string& reviewedAt) = 0;
};
