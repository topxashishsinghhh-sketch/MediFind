#pragma once
#include "csv_repository.h"
#include "user.h"
#include "product.h"
#include "shared.h"
#include <string>
#include <memory>
#include <mutex>
#include <sqlite3.h>
#include <optional>
#include <vector>
#include <map>

// Forward declaration for migration system
class Migration;

// Base interface for all repositories (extends CsvRepository concept)
template<typename T>
class IRepository {
public:
    virtual ~IRepository() = default;
    virtual std::optional<T> findById(int id) = 0;
    virtual std::vector<T> findAll() = 0;
    virtual int create(T item) = 0;
    virtual bool update(int id, const T& item) = 0;
    virtual bool remove(int id) = 0;
    virtual bool exists(int id) = 0;
};

// SQLite-backed repository implementation
// Maintains same API as CsvRepository but with ACID transactions, WAL mode, and concurrency
template<typename T>
class SqliteRepository : public IRepository<T> {
protected:
    std::string dbPath;
    std::string tableName;
    std::mutex mutex;
    sqlite3* db = nullptr;
    int nextId = 1;
    std::map<int, T> cache;  // In-memory cache for fast reads
    
    // Pure virtual methods that derived classes must implement
    virtual std::string createTableSql() const = 0;
    virtual std::string insertSql() const = 0;
    virtual std::string updateSql() const = 0;
    virtual void bindInsert(sqlite3_stmt* stmt, const T& item, int id) const = 0;
    virtual void bindUpdate(sqlite3_stmt* stmt, const T& item) const = 0;
    virtual T rowToEntity(sqlite3_stmt* stmt) const = 0;
    virtual int getEntityId(const T& item) const = 0;
    virtual void setEntityId(T& item, int id) const = 0;
    
    // Optional: custom WHERE clause for findById (default: WHERE id = ?)
    virtual std::string findByIdWhere() const { return "id = ?"; }
    
    // Optional: custom indexes to create
    virtual std::vector<std::string> createIndexSql() const { return {}; }
    
    // Optional: trigger schema updates on migration
    virtual int schemaVersion() const { return 1; }
    virtual std::vector<std::string> migrationSql(int fromVersion) const { return {}; }

    void openDatabase() {
        if (db) return;
        
        int rc = sqlite3_open_v2(dbPath.c_str(), &db, 
            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, nullptr);
        if (rc != SQLITE_OK) {
            throw std::runtime_error("Cannot open database: " + std::string(sqlite3_errmsg(db)));
        }
        
        // Enable WAL mode for concurrent reads
        execute("PRAGMA journal_mode=WAL;");
        // Foreign keys
        execute("PRAGMA foreign_keys=ON;");
        // Better performance
        execute("PRAGMA synchronous=NORMAL;");
        execute("PRAGMA cache_size=-32768;");  // 32MB cache
        execute("PRAGMA temp_store=MEMORY;");
        execute("PRAGMA mmap_size=268435456;");  // 256MB mmap
        
        // Create table
        execute(createTableSql());
        
        // Create indexes
        for (const auto& idxSql : createIndexSql()) {
            execute(idxSql);
        }
        
        // Run migrations
        runMigrations();
        
        // Load cache
        reloadCache();
    }
    
    void closeDatabase() {
        if (db) {
            sqlite3_close(db);
            db = nullptr;
        }
    }
    
    void execute(const std::string& sql) {
        char* errMsg = nullptr;
        int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
        if (rc != SQLITE_OK) {
            std::string msg = errMsg ? errMsg : "Unknown error";
            sqlite3_free(errMsg);
            throw std::runtime_error("SQL error: " + msg + " (query: " + sql + ")");
        }
    }
    
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> prepare(const std::string& sql) {
        sqlite3_stmt* stmt;
        int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
        if (rc != SQLITE_OK) {
            throw std::runtime_error("Prepare failed: " + std::string(sqlite3_errmsg(db)));
        }
        return std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>(stmt, sqlite3_finalize);
    }
    
    void reloadCache() {
        cache.clear();
        nextId = 1;
        
        auto stmt = prepare("SELECT * FROM " + tableName + " ORDER BY id");
        while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
            T item = rowToEntity(stmt.get());
            int id = getEntityId(item);
            cache[id] = item;
            if (id >= nextId) nextId = id + 1;
        }
    }
    
    void runMigrations() {
        // Create migration tracking table
        execute(R"(
            CREATE TABLE IF NOT EXISTS _migrations (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                table_name TEXT NOT NULL,
                version INTEGER NOT NULL,
                applied_at TEXT DEFAULT (datetime('now')),
                UNIQUE(table_name, version)
            );
        )");
        
        // Get current version
        int currentVersion = 0;
        auto stmt = prepare("SELECT MAX(version) FROM _migrations WHERE table_name = ?");
        sqlite3_bind_text(stmt.get(), 1, tableName.c_str(), -1, SQLITE_STATIC);
        if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
            currentVersion = sqlite3_column_int(stmt.get(), 0);
        }
        
        // Apply migrations
        int targetVersion = schemaVersion();
        for (int v = currentVersion + 1; v <= targetVersion; ++v) {
            for (const auto& sql : migrationSql(v)) {
                execute(sql);
            }
            // Record migration
            auto migStmt = prepare("INSERT INTO _migrations (table_name, version) VALUES (?, ?)");
            sqlite3_bind_text(migStmt.get(), 1, tableName.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_int(migStmt.get(), 2, v);
            sqlite3_step(migStmt.get());
        }
    }

public:
    SqliteRepository(const std::string& dbPath_, const std::string& tableName_)
        : dbPath(dbPath_), tableName(tableName_) {
        openDatabase();
    }
    
    ~SqliteRepository() {
        closeDatabase();
    }
    
    // Non-copyable, movable
    SqliteRepository(const SqliteRepository&) = delete;
    SqliteRepository& operator=(const SqliteRepository&) = delete;
    SqliteRepository(SqliteRepository&& other) noexcept 
        : dbPath(std::move(other.dbPath)), tableName(std::move(other.tableName)),
          db(other.db), nextId(other.nextId), cache(std::move(other.cache)) {
        other.db = nullptr;
    }
    SqliteRepository& operator=(SqliteRepository&& other) noexcept {
        if (this != &other) {
            closeDatabase();
            dbPath = std::move(other.dbPath);
            tableName = std::move(other.tableName);
            db = other.db;
            nextId = other.nextId;
            cache = std::move(other.cache);
            other.db = nullptr;
        }
        return *this;
    }
    
    std::optional<T> findById(int id) override {
        std::lock_guard<std::mutex> lock(mutex);
        
        // Check cache first
        auto it = cache.find(id);
        if (it != cache.end()) return it->second;
        
        // Query database
        auto stmt = prepare("SELECT * FROM " + tableName + " WHERE " + findByIdWhere());
        sqlite3_bind_int(stmt.get(), 1, id);
        
        if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
            T item = rowToEntity(stmt.get());
            cache[id] = item;
            return item;
        }
        return std::nullopt;
    }
    
    std::vector<T> findAll() override {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<T> result;
        result.reserve(cache.size());
        for (auto& [id, item] : cache) {
            result.push_back(item);
        }
        return result;
    }
    
    int create(T item) override {
        std::lock_guard<std::mutex> lock(mutex);
        
        int id = nextId++;
        setEntityId(item, id);
        
        auto stmt = prepare(insertSql());
        bindInsert(stmt.get(), item, id);
        
        int rc = sqlite3_step(stmt.get());
        if (rc != SQLITE_DONE) {
            throw std::runtime_error("Insert failed: " + std::string(sqlite3_errmsg(db)));
        }
        
        cache[id] = item;
        return id;
    }
    
    bool update(int id, const T& item) override {
        std::lock_guard<std::mutex> lock(mutex);
        
        if (cache.find(id) == cache.end()) return false;
        
        auto stmt = prepare(updateSql());
        bindUpdate(stmt.get(), item);
        sqlite3_bind_int(stmt.get(), sqlite3_bind_parameter_count(stmt.get()), id);
        
        int rc = sqlite3_step(stmt.get());
        if (rc != SQLITE_DONE) return false;
        
        cache[id] = item;
        return true;
    }
    
    bool remove(int id) override {
        std::lock_guard<std::mutex> lock(mutex);
        
        if (cache.erase(id) == 0) return false;
        
        auto stmt = prepare("DELETE FROM " + tableName + " WHERE id = ?");
        sqlite3_bind_int(stmt.get(), 1, id);
        
        return sqlite3_step(stmt.get()) == SQLITE_DONE;
    }
    
    bool exists(int id) override {
        std::lock_guard<std::mutex> lock(mutex);
        return cache.find(id) != cache.end();
    }
    
    // Transaction support
    template<typename F>
    auto transaction(F&& func) -> decltype(func()) {
        std::lock_guard<std::mutex> lock(mutex);
        
        execute("BEGIN IMMEDIATE TRANSACTION;");
        try {
            auto result = func();
            execute("COMMIT;");
            return result;
        } catch (...) {
            execute("ROLLBACK;");
            throw;
        }
    }
    
    // Batch operations
    std::vector<int> createBatch(std::vector<T> items) {
        return transaction([&]() {
            std::vector<int> ids;
            ids.reserve(items.size());
            for (auto& item : items) {
                ids.push_back(create(item));
            }
            return ids;
        });
    }
    
    // Raw query for complex operations
    template<typename F>
    void query(const std::string& sql, F&& callback) {
        std::lock_guard<std::mutex> lock(mutex);
        auto stmt = prepare(sql);
        while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
            callback(stmt.get());
        }
    }
    
    // Get database path (for backup)
    const std::string& getDbPath() const { return dbPath; }
    
    // Backup database to file (uses SQLite backup API)
    bool backupTo(const std::string& destPath) {
        std::lock_guard<std::mutex> lock(mutex);
        
        sqlite3* destDb = nullptr;
        int rc = sqlite3_open_v2(destPath.c_str(), &destDb, 
            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
        if (rc != SQLITE_OK) return false;
        
        sqlite3_backup* backup = sqlite3_backup_init(destDb, "main", db, "main");
        if (!backup) {
            sqlite3_close(destDb);
            return false;
        }
        
        rc = sqlite3_backup_step(backup, -1);
        sqlite3_backup_finish(backup);
        sqlite3_close(destDb);
        
        return rc == SQLITE_DONE;
    }
};

// Specialized repositories for each entity
// These are declared here but implemented in .cpp files

// UserRepository
class UserRepository : public SqliteRepository<User> {
public:
    UserRepository(const std::string& dbPath);
    
    std::optional<User> findByEmail(const std::string& email);
    bool emailExists(const std::string& email);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const User& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const User& item) const override;
    User rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const User& item) const override;
    void setEntityId(User& item, int id) const override;
    std::string findByIdWhere() const override { return "id = ?"; }
    std::vector<std::string> createIndexSql() const override;
};

// ProductRepository
class ProductRepository : public SqliteRepository<Product> {
public:
    ProductRepository(const std::string& dbPath);
    
    std::vector<Product> findByCategory(ProductCategory category);
    std::vector<Product> search(const std::string& query);
    bool existsByNameAndBrand(const std::string& name, const std::string& brand);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const Product& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const Product& item) const override;
    Product rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const Product& item) const override;
    void setEntityId(Product& item, int id) const override;
    std::vector<std::string> createIndexSql() const override;
};

// BatchRepository
class BatchRepository : public SqliteRepository<Batch> {
public:
    BatchRepository(const std::string& dbPath);
    
    std::vector<Batch> findByProduct(int productId);
    std::vector<Batch> findExpired();
    std::vector<Batch> findLowStock(int threshold = 10);
    bool reserveStock(int batchId, int quantity);
    bool releaseStock(int batchId, int quantity);
    bool deductStock(int batchId, int quantity);
    bool updateBatch(int id, const Batch& batch);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const Batch& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const Batch& item) const override;
    Batch rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const Batch& item) const override;
    void setEntityId(Batch& item, int id) const override;
    std::vector<std::string> createIndexSql() const override;
};

// OrderRepository
class OrderRepository : public SqliteRepository<Order> {
public:
    OrderRepository(const std::string& dbPath);
    
    std::vector<Order> findByCustomer(int customerId);
    std::vector<Order> findByStatus(const std::string& status);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const Order& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const Order& item) const override;
    Order rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const Order& item) const override;
    void setEntityId(Order& item, int id) const override;
    std::vector<std::string> createIndexSql() const override;
};

// OrderItemRepository
class OrderItemRepository : public SqliteRepository<OrderItem> {
public:
    OrderItemRepository(const std::string& dbPath);
    
    std::vector<OrderItem> findByOrder(int orderId);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const OrderItem& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const OrderItem& item) const override;
    OrderItem rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const OrderItem& item) const override;
    void setEntityId(OrderItem& item, int id) const override;
    std::vector<std::string> createIndexSql() const override;
};

// PrescriptionRepository
class PrescriptionRepository : public SqliteRepository<Prescription> {
public:
    PrescriptionRepository(const std::string& dbPath);
    
    std::vector<Prescription> findByCustomer(int customerId);
    std::vector<Prescription> findByStatus(const std::string& status);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const Prescription& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const Prescription& item) const override;
    Prescription rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const Prescription& item) const override;
    void setEntityId(Prescription& item, int id) const override;
    std::vector<std::string> createIndexSql() const override;
};

// AddressRepository
class AddressRepository : public SqliteRepository<Address> {
public:
    AddressRepository(const std::string& dbPath);
    
    std::vector<Address> findByCustomer(int customerId);
    std::optional<Address> findDefault(int customerId);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const Address& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const Address& item) const override;
    Address rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const Address& item) const override;
    void setEntityId(Address& item, int id) const override;
    std::vector<std::string> createIndexSql() const override;
};

// NotificationRepository
class NotificationRepository : public SqliteRepository<Notification> {
public:
    NotificationRepository(const std::string& dbPath);
    
    std::vector<Notification> findByUser(int userId, bool unreadOnly = false);
    bool markAsRead(int id);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const Notification& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const Notification& item) const override;
    Notification rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const Notification& item) const override;
    void setEntityId(Notification& item, int id) const override;
    std::vector<std::string> createIndexSql() const override;
};

// AuditLogRepository
class AuditLogRepository : public SqliteRepository<AuditLog> {
public:
    AuditLogRepository(const std::string& dbPath);
    
    std::vector<AuditLog> findByUser(int userId);
    std::vector<AuditLog> findByEntity(const std::string& entityType, int entityId);
    std::vector<AuditLog> findByDateRange(const std::string& from, const std::string& to);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const AuditLog& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const AuditLog& item) const override;
    AuditLog rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const AuditLog& item) const override;
    void setEntityId(AuditLog& item, int id) const override;
    std::vector<std::string> createIndexSql() const override;
};

// SupplierRepository
class SupplierRepository : public SqliteRepository<Supplier> {
public:
    SupplierRepository(const std::string& dbPath);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const Supplier& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const Supplier& item) const override;
    Supplier rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const Supplier& item) const override;
    void setEntityId(Supplier& item, int id) const override;
    std::vector<std::string> createIndexSql() const override;
};

// PurchaseOrderRepository
class PurchaseOrderRepository : public SqliteRepository<struct PurchaseOrder> {
public:
    PurchaseOrderRepository(const std::string& dbPath);
    
    std::vector<PurchaseOrder> findByStatus(const std::string& status);
    std::vector<PurchaseOrder> findBySupplier(int supplierId);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const PurchaseOrder& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const PurchaseOrder& item) const override;
    PurchaseOrder rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const PurchaseOrder& item) const override;
    void setEntityId(PurchaseOrder& item, int id) const override;
    std::vector<std::string> createIndexSql() const override;
};

// PurchaseOrderItemRepository
class PurchaseOrderItemRepository : public SqliteRepository<struct PurchaseOrderItem> {
public:
    PurchaseOrderItemRepository(const std::string& dbPath);
    
    std::vector<PurchaseOrderItem> findByOrder(int orderId);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const PurchaseOrderItem& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const PurchaseOrderItem& item) const override;
    PurchaseOrderItem rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const PurchaseOrderItem& item) const override;
    void setEntityId(PurchaseOrderItem& item, int id) const override;
    std::vector<std::string> createIndexSql() const override;
};

// MedicineDetailRepository
class MedicineDetailRepository : public SqliteRepository<MedicineDetail> {
public:
    MedicineDetailRepository(const std::string& dbPath);
    
    std::optional<MedicineDetail> findByProduct(int productId);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const MedicineDetail& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const MedicineDetail& item) const override;
    MedicineDetail rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const MedicineDetail& item) const override;
    void setEntityId(MedicineDetail& item, int id) const override;
};

// HealthcareDetailRepository
class HealthcareDetailRepository : public SqliteRepository<HealthcareDetail> {
public:
    HealthcareDetailRepository(const std::string& dbPath);
    
    std::optional<HealthcareDetail> findByProduct(int productId);
    
protected:
    std::string createTableSql() const override;
    std::string insertSql() const override;
    std::string updateSql() const override;
    void bindInsert(sqlite3_stmt* stmt, const HealthcareDetail& item, int id) const override;
    void bindUpdate(sqlite3_stmt* stmt, const HealthcareDetail& item) const override;
    HealthcareDetail rowToEntity(sqlite3_stmt* stmt) const override;
    int getEntityId(const HealthcareDetail& item) const override;
    void setEntityId(HealthcareDetail& item, int id) const override;
};
