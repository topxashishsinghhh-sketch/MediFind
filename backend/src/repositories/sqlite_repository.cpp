#include "repositories/sqlite_repository.h"
#include "user.h"
#include "product.h"
#include "shared.h"
#include <nlohmann/json.hpp>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <ctime>

using json = nlohmann::json;

static std::string currentTimeIso() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&timeT), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

// ============================================================================
// UserRepository
// ============================================================================

UserRepository::UserRepository(const std::string& dbPath)
    : SqliteRepository<User>(dbPath, "users") {}

std::string UserRepository::createTableSql() const {
    return R"(
        CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY,
            email TEXT UNIQUE NOT NULL,
            password_hash TEXT NOT NULL,
            role TEXT NOT NULL CHECK (role IN ('customer','employee','admin')),
            full_name TEXT NOT NULL,
            phone TEXT,
            created_at TEXT NOT NULL
        );
    )";
}

std::string UserRepository::insertSql() const {
    return "INSERT INTO users (id, email, password_hash, role, full_name, phone, created_at) VALUES (?, ?, ?, ?, ?, ?, ?);";
}

std::string UserRepository::updateSql() const {
    return "UPDATE users SET email=?, password_hash=?, role=?, full_name=?, phone=?, created_at=? WHERE id=?;";
}

void UserRepository::bindInsert(sqlite3_stmt* stmt, const User& item, int id) const {
    sqlite3_bind_int(stmt, 1, id);
    sqlite3_bind_text(stmt, 2, item.email.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, item.passwordHash.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, roleToString(item.role).c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, item.fullName.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, item.phone.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, item.createdAt.c_str(), -1, SQLITE_STATIC);
}

void UserRepository::bindUpdate(sqlite3_stmt* stmt, const User& item) const {
    sqlite3_bind_text(stmt, 1, item.email.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, item.passwordHash.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, roleToString(item.role).c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.fullName.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, item.phone.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, item.createdAt.c_str(), -1, SQLITE_STATIC);
}

User UserRepository::rowToEntity(sqlite3_stmt* stmt) const {
    User user;
    user.setId(sqlite3_column_int(stmt, 0));
    user.email = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    user.passwordHash = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    user.role = stringToRole(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3)));
    user.fullName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    user.phone = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
    user.createdAt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
    return user;
}

int UserRepository::getEntityId(const User& item) const { return item.id(); }
void UserRepository::setEntityId(User& item, int id) const { item.setId(id); }

std::vector<std::string> UserRepository::createIndexSql() const {
    return {
        "CREATE INDEX IF NOT EXISTS idx_users_email ON users(email);",
        "CREATE INDEX IF NOT EXISTS idx_users_role ON users(role);"
    };
}

std::optional<User> UserRepository::findByEmail(const std::string& email) {
    std::lock_guard<std::mutex> lock(mutex);
    
    // Check cache first
    for (auto& [id, user] : cache) {
        if (user.email == email) return user;
    }
    
    auto stmt = prepare("SELECT * FROM users WHERE email = ?");
    sqlite3_bind_text(stmt.get(), 1, email.c_str(), -1, SQLITE_STATIC);
    
    if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        User user = rowToEntity(stmt.get());
        cache[user.id()] = user;
        return user;
    }
    return std::nullopt;
}

bool UserRepository::emailExists(const std::string& email) {
    return findByEmail(email).has_value();
}

// ============================================================================
// ProductRepository
// ============================================================================

ProductRepository::ProductRepository(const std::string& dbPath)
    : SqliteRepository<Product>(dbPath, "products") {}

std::string ProductRepository::createTableSql() const {
    return R"(
        CREATE TABLE IF NOT EXISTS products (
            id INTEGER PRIMARY KEY,
            name TEXT NOT NULL,
            brand TEXT NOT NULL,
            category TEXT NOT NULL CHECK (category IN ('medicine','healthcare')),
            manufacturer TEXT NOT NULL,
            strength TEXT,
            dosage_form TEXT,
            prescription_required INTEGER DEFAULT 0,
            description TEXT,
            image_url TEXT,
            where_to_use TEXT DEFAULT '',
            how_when_to_use TEXT DEFAULT '',
            safe_age_group TEXT DEFAULT '',
            restricted_age_group TEXT DEFAULT '',
            restriction_level TEXT DEFAULT 'otc',
            suitable_for TEXT DEFAULT '',
            contraindications TEXT DEFAULT '',
            pregnancy_category TEXT DEFAULT '',
            lactation_safety TEXT DEFAULT '',
            renal_impairment TEXT DEFAULT '',
            hepatic_impairment TEXT DEFAULT '',
            drug_interactions TEXT DEFAULT '',
            side_effects TEXT DEFAULT '',
            storage_instructions TEXT DEFAULT '',
            is_archived INTEGER DEFAULT 0,
            created_at TEXT NOT NULL,
            UNIQUE(name, brand)
        );
    )";
}

std::string ProductRepository::insertSql() const {
    return "INSERT INTO products (id, name, brand, category, manufacturer, strength, dosage_form, prescription_required, description, image_url, where_to_use, how_when_to_use, safe_age_group, restricted_age_group, restriction_level, suitable_for, contraindications, pregnancy_category, lactation_safety, renal_impairment, hepatic_impairment, drug_interactions, side_effects, storage_instructions, is_archived, created_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";
}

std::string ProductRepository::updateSql() const {
    return "UPDATE products SET name=?, brand=?, category=?, manufacturer=?, strength=?, dosage_form=?, prescription_required=?, description=?, image_url=?, where_to_use=?, how_when_to_use=?, safe_age_group=?, restricted_age_group=?, restriction_level=?, suitable_for=?, contraindications=?, pregnancy_category=?, lactation_safety=?, renal_impairment=?, hepatic_impairment=?, drug_interactions=?, side_effects=?, storage_instructions=?, is_archived=?, created_at=? WHERE id=?;";
}

void ProductRepository::bindInsert(sqlite3_stmt* stmt, const Product& item, int id) const {
    sqlite3_bind_int(stmt, 1, id);
    sqlite3_bind_text(stmt, 2, item.name.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, item.brand.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, categoryToString(item.category).c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, item.manufacturer.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, item.strength.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, item.dosageForm.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 8, item.prescriptionRequired ? 1 : 0);
    sqlite3_bind_text(stmt, 9, item.description.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 10, item.imageUrl.c_str(), -1, SQLITE_STATIC);
    // Beneficiary information fields
    sqlite3_bind_text(stmt, 11, item.whereToUse.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 12, item.howWhenToUse.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 13, item.safeAgeGroup.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 14, item.restrictedAgeGroup.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 15, item.restrictionLevel.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 16, item.suitableFor.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 17, item.contraindications.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 18, item.pregnancyCategory.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 19, item.lactationSafety.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 20, item.renalImpairment.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 21, item.hepaticImpairment.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 22, item.drugInteractions.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 23, item.sideEffects.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 24, item.storageInstructions.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 25, item.isArchived ? 1 : 0);
    sqlite3_bind_text(stmt, 26, item.createdAt.c_str(), -1, SQLITE_STATIC);
}

void ProductRepository::bindUpdate(sqlite3_stmt* stmt, const Product& item) const {
    sqlite3_bind_text(stmt, 1, item.name.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, item.brand.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, categoryToString(item.category).c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.manufacturer.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, item.strength.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, item.dosageForm.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 7, item.prescriptionRequired ? 1 : 0);
    sqlite3_bind_text(stmt, 8, item.description.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 9, item.imageUrl.c_str(), -1, SQLITE_STATIC);
    // Beneficiary information fields
    sqlite3_bind_text(stmt, 10, item.whereToUse.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 11, item.howWhenToUse.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 12, item.safeAgeGroup.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 13, item.restrictedAgeGroup.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 14, item.restrictionLevel.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 15, item.suitableFor.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 16, item.contraindications.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 17, item.pregnancyCategory.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 18, item.lactationSafety.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 19, item.renalImpairment.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 20, item.hepaticImpairment.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 21, item.drugInteractions.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 22, item.sideEffects.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 23, item.storageInstructions.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 24, item.isArchived ? 1 : 0);
    sqlite3_bind_text(stmt, 25, item.createdAt.c_str(), -1, SQLITE_STATIC);
}

Product ProductRepository::rowToEntity(sqlite3_stmt* stmt) const {
    Product p;
    p.setId(sqlite3_column_int(stmt, 0));
    p.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    p.brand = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    p.category = stringToCategory(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3)));
    p.manufacturer = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    p.strength = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
    p.dosageForm = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
    p.prescriptionRequired = sqlite3_column_int(stmt, 7) != 0;
    p.description = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8));
    p.imageUrl = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 9));
    // Beneficiary information fields
    p.whereToUse = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 10));
    p.howWhenToUse = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 11));
    p.safeAgeGroup = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 12));
    p.restrictedAgeGroup = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 13));
    p.restrictionLevel = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 14));
    p.suitableFor = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 15));
    p.contraindications = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 16));
    p.pregnancyCategory = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 17));
    p.lactationSafety = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 18));
    p.renalImpairment = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 19));
    p.hepaticImpairment = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 20));
    p.drugInteractions = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 21));
    p.sideEffects = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 22));
    p.storageInstructions = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 23));
    p.isArchived = sqlite3_column_int(stmt, 24) != 0;
    p.createdAt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 25));
    return p;
}

int ProductRepository::getEntityId(const Product& item) const { return item.id(); }
void ProductRepository::setEntityId(Product& item, int id) const { item.setId(id); }

std::vector<std::string> ProductRepository::createIndexSql() const {
    return {
        "CREATE INDEX IF NOT EXISTS idx_products_category ON products(category);",
        "CREATE INDEX IF NOT EXISTS idx_products_name_brand ON products(name, brand);",
        "CREATE INDEX IF NOT EXISTS idx_products_archived ON products(is_archived);"
    };
}

std::vector<Product> ProductRepository::findByCategory(ProductCategory category) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<Product> result;
    
    auto stmt = prepare("SELECT * FROM products WHERE category = ? AND is_archived = 0 ORDER BY name");
    sqlite3_bind_text(stmt.get(), 1, categoryToString(category).c_str(), -1, SQLITE_STATIC);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

std::vector<Product> ProductRepository::search(const std::string& query) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<Product> result;
    std::string pattern = "%" + query + "%";
    
    auto stmt = prepare(R"(
        SELECT * FROM products 
        WHERE is_archived = 0 
        AND (name LIKE ? OR brand LIKE ? OR manufacturer LIKE ? OR description LIKE ?)
        ORDER BY name
    )");
    
    for (int i = 1; i <= 4; ++i) {
        sqlite3_bind_text(stmt.get(), i, pattern.c_str(), -1, SQLITE_STATIC);
    }
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

bool ProductRepository::existsByNameAndBrand(const std::string& name, const std::string& brand) {
    std::lock_guard<std::mutex> lock(mutex);
    auto stmt = prepare("SELECT 1 FROM products WHERE name = ? AND brand = ?");
    sqlite3_bind_text(stmt.get(), 1, name.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt.get(), 2, brand.c_str(), -1, SQLITE_STATIC);
    return sqlite3_step(stmt.get()) == SQLITE_ROW;
}

// ============================================================================
// BatchRepository
// ============================================================================

BatchRepository::BatchRepository(const std::string& dbPath)
    : SqliteRepository<Batch>(dbPath, "batches") {}

std::string BatchRepository::createTableSql() const {
    return R"(
        CREATE TABLE IF NOT EXISTS batches (
            id INTEGER PRIMARY KEY,
            product_id INTEGER NOT NULL,
            manufacturing_date TEXT NOT NULL,
            expiry_date TEXT NOT NULL,
            purchase_price REAL NOT NULL,
            selling_price REAL NOT NULL,
            physical_quantity INTEGER NOT NULL DEFAULT 0,
            reserved_quantity INTEGER NOT NULL DEFAULT 0,
            blocked_quantity INTEGER NOT NULL DEFAULT 0,
            supplier_id INTEGER,
            is_expired INTEGER DEFAULT 0,
            is_blocked INTEGER DEFAULT 0,
            FOREIGN KEY (product_id) REFERENCES products(id)
        );
    )";
}

std::string BatchRepository::insertSql() const {
    return "INSERT INTO batches (id, product_id, manufacturing_date, expiry_date, purchase_price, selling_price, physical_quantity, reserved_quantity, blocked_quantity, supplier_id, is_expired, is_blocked) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";
}

std::string BatchRepository::updateSql() const {
    return "UPDATE batches SET product_id=?, manufacturing_date=?, expiry_date=?, purchase_price=?, selling_price=?, physical_quantity=?, reserved_quantity=?, blocked_quantity=?, supplier_id=?, is_expired=?, is_blocked=? WHERE id=?;";
}

void BatchRepository::bindInsert(sqlite3_stmt* stmt, const Batch& item, int id) const {
    sqlite3_bind_int(stmt, 1, id);
    sqlite3_bind_int(stmt, 2, item.productId);
    sqlite3_bind_text(stmt, 3, item.manufacturingDate.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.expiryDate.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 5, item.purchasePrice);
    sqlite3_bind_double(stmt, 6, item.sellingPrice);
    sqlite3_bind_int(stmt, 7, item.physicalQuantity);
    sqlite3_bind_int(stmt, 8, item.reservedQuantity);
    sqlite3_bind_int(stmt, 9, item.blockedQuantity);
    sqlite3_bind_int(stmt, 10, item.supplierId);
    sqlite3_bind_int(stmt, 11, item.isExpired ? 1 : 0);
    sqlite3_bind_int(stmt, 12, item.isBlocked ? 1 : 0);
}

void BatchRepository::bindUpdate(sqlite3_stmt* stmt, const Batch& item) const {
    sqlite3_bind_int(stmt, 1, item.productId);
    sqlite3_bind_text(stmt, 2, item.manufacturingDate.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, item.expiryDate.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 4, item.purchasePrice);
    sqlite3_bind_double(stmt, 5, item.sellingPrice);
    sqlite3_bind_int(stmt, 6, item.physicalQuantity);
    sqlite3_bind_int(stmt, 7, item.reservedQuantity);
    sqlite3_bind_int(stmt, 8, item.blockedQuantity);
    sqlite3_bind_int(stmt, 9, item.supplierId);
    sqlite3_bind_int(stmt, 10, item.isExpired ? 1 : 0);
    sqlite3_bind_int(stmt, 11, item.isBlocked ? 1 : 0);
}

Batch BatchRepository::rowToEntity(sqlite3_stmt* stmt) const {
    Batch b;
    b.setId(sqlite3_column_int(stmt, 0));
    b.productId = sqlite3_column_int(stmt, 1);
    b.manufacturingDate = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    b.expiryDate = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    b.purchasePrice = sqlite3_column_double(stmt, 4);
    b.sellingPrice = sqlite3_column_double(stmt, 5);
    b.physicalQuantity = sqlite3_column_int(stmt, 6);
    b.reservedQuantity = sqlite3_column_int(stmt, 7);
    b.blockedQuantity = sqlite3_column_int(stmt, 8);
    b.supplierId = sqlite3_column_int(stmt, 9);
    b.isExpired = sqlite3_column_int(stmt, 10) != 0;
    b.isBlocked = sqlite3_column_int(stmt, 11) != 0;
    return b;
}

int BatchRepository::getEntityId(const Batch& item) const { return item.id(); }
void BatchRepository::setEntityId(Batch& item, int id) const { item.setId(id); }

std::vector<std::string> BatchRepository::createIndexSql() const {
    return {
        "CREATE INDEX IF NOT EXISTS idx_batches_product ON batches(product_id);",
        "CREATE INDEX IF NOT EXISTS idx_batches_expiry ON batches(expiry_date);",
        "CREATE INDEX IF NOT EXISTS idx_batches_expired ON batches(is_expired);",
        "CREATE INDEX IF NOT EXISTS idx_batches_blocked ON batches(is_blocked);"
    };
}

std::vector<Batch> BatchRepository::findByProduct(int productId) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<Batch> result;
    
    auto stmt = prepare("SELECT * FROM batches WHERE product_id = ? ORDER BY expiry_date");
    sqlite3_bind_int(stmt.get(), 1, productId);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

std::vector<Batch> BatchRepository::findExpired() {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<Batch> result;
    std::string today = currentTimeIso().substr(0, 10);
    
    auto stmt = prepare("SELECT * FROM batches WHERE is_expired = 0 AND expiry_date < ? ORDER BY expiry_date");
    sqlite3_bind_text(stmt.get(), 1, today.c_str(), -1, SQLITE_STATIC);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

std::vector<Batch> BatchRepository::findLowStock(int threshold) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<Batch> result;
    
    auto stmt = prepare(R"(
        SELECT * FROM batches 
        WHERE is_expired = 0 AND is_blocked = 0 
        AND (physical_quantity - reserved_quantity - blocked_quantity) <= ?
        ORDER BY (physical_quantity - reserved_quantity - blocked_quantity)
    )");
    sqlite3_bind_int(stmt.get(), 1, threshold);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

bool BatchRepository::reserveStock(int batchId, int quantity) {
    return transaction([&]() {
        auto stmt = prepare("UPDATE batches SET reserved_quantity = reserved_quantity + ? WHERE id = ? AND is_expired = 0 AND is_blocked = 0 AND (physical_quantity - reserved_quantity - blocked_quantity) >= ?");
        sqlite3_bind_int(stmt.get(), 1, quantity);
        sqlite3_bind_int(stmt.get(), 2, batchId);
        sqlite3_bind_int(stmt.get(), 3, quantity);
        int rc = sqlite3_step(stmt.get());
        if (rc == SQLITE_DONE && sqlite3_changes(db) > 0) {
            // Update cache
            auto it = cache.find(batchId);
            if (it != cache.end()) {
                it->second.reservedQuantity += quantity;
            }
            return true;
        }
        return false;
    });
}

bool BatchRepository::releaseStock(int batchId, int quantity) {
    return transaction([&]() {
        auto stmt = prepare("UPDATE batches SET reserved_quantity = reserved_quantity - ? WHERE id = ? AND reserved_quantity >= ?");
        sqlite3_bind_int(stmt.get(), 1, quantity);
        sqlite3_bind_int(stmt.get(), 2, batchId);
        sqlite3_bind_int(stmt.get(), 3, quantity);
        int rc = sqlite3_step(stmt.get());
        if (rc == SQLITE_DONE && sqlite3_changes(db) > 0) {
            auto it = cache.find(batchId);
            if (it != cache.end()) {
                it->second.reservedQuantity -= quantity;
            }
            return true;
        }
        return false;
    });
}

bool BatchRepository::deductStock(int batchId, int quantity) {
    return transaction([&]() {
        auto stmt = prepare("UPDATE batches SET physical_quantity = physical_quantity - ?, reserved_quantity = reserved_quantity - ? WHERE id = ? AND physical_quantity >= ? AND reserved_quantity >= ?");
        sqlite3_bind_int(stmt.get(), 1, quantity);
        sqlite3_bind_int(stmt.get(), 2, quantity);
        sqlite3_bind_int(stmt.get(), 3, batchId);
        sqlite3_bind_int(stmt.get(), 4, quantity);
        sqlite3_bind_int(stmt.get(), 5, quantity);
        int rc = sqlite3_step(stmt.get());
        if (rc == SQLITE_DONE && sqlite3_changes(db) > 0) {
            auto it = cache.find(batchId);
            if (it != cache.end()) {
                it->second.physicalQuantity -= quantity;
                it->second.reservedQuantity -= quantity;
            }
            return true;
        }
        return false;
    });
}

bool BatchRepository::updateBatch(int id, const Batch& batch) {
    return update(id, batch);
}

// ============================================================================
// OrderRepository
// ============================================================================

OrderRepository::OrderRepository(const std::string& dbPath)
    : SqliteRepository<Order>(dbPath, "orders") {}

std::string OrderRepository::createTableSql() const {
    return R"(
        CREATE TABLE IF NOT EXISTS orders (
            id INTEGER PRIMARY KEY,
            customer_id INTEGER NOT NULL,
            status TEXT NOT NULL,
            total_amount REAL NOT NULL,
            payment_status TEXT NOT NULL,
            created_at TEXT NOT NULL,
            updated_at TEXT NOT NULL,
            delivery_address TEXT NOT NULL
        );
    )";
}

std::string OrderRepository::insertSql() const {
    return "INSERT INTO orders (id, customer_id, status, total_amount, payment_status, created_at, updated_at, delivery_address) VALUES (?, ?, ?, ?, ?, ?, ?, ?);";
}

std::string OrderRepository::updateSql() const {
    return "UPDATE orders SET customer_id=?, status=?, total_amount=?, payment_status=?, created_at=?, updated_at=?, delivery_address=? WHERE id=?;";
}

void OrderRepository::bindInsert(sqlite3_stmt* stmt, const Order& item, int id) const {
    sqlite3_bind_int(stmt, 1, id);
    sqlite3_bind_int(stmt, 2, item.customerId);
    sqlite3_bind_text(stmt, 3, item.status.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 4, item.totalAmount);
    sqlite3_bind_text(stmt, 5, item.paymentStatus.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, item.createdAt.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, item.updatedAt.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 8, item.deliveryAddress.c_str(), -1, SQLITE_STATIC);
}

void OrderRepository::bindUpdate(sqlite3_stmt* stmt, const Order& item) const {
    sqlite3_bind_int(stmt, 1, item.customerId);
    sqlite3_bind_text(stmt, 2, item.status.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 3, item.totalAmount);
    sqlite3_bind_text(stmt, 4, item.paymentStatus.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, item.createdAt.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, item.updatedAt.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, item.deliveryAddress.c_str(), -1, SQLITE_STATIC);
}

Order OrderRepository::rowToEntity(sqlite3_stmt* stmt) const {
    Order o;
    o.setId(sqlite3_column_int(stmt, 0));
    o.customerId = sqlite3_column_int(stmt, 1);
    o.status = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    o.totalAmount = sqlite3_column_double(stmt, 3);
    o.paymentStatus = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    o.createdAt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
    o.updatedAt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
    o.deliveryAddress = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
    return o;
}

int OrderRepository::getEntityId(const Order& item) const { return item.id(); }
void OrderRepository::setEntityId(Order& item, int id) const { item.setId(id); }

std::vector<std::string> OrderRepository::createIndexSql() const {
    return {
        "CREATE INDEX IF NOT EXISTS idx_orders_customer ON orders(customer_id);",
        "CREATE INDEX IF NOT EXISTS idx_orders_status ON orders(status);",
        "CREATE INDEX IF NOT EXISTS idx_orders_created ON orders(created_at);"
    };
}

std::vector<Order> OrderRepository::findByCustomer(int customerId) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<Order> result;
    
    auto stmt = prepare("SELECT * FROM orders WHERE customer_id = ? ORDER BY created_at DESC");
    sqlite3_bind_int(stmt.get(), 1, customerId);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

std::vector<Order> OrderRepository::findByStatus(const std::string& status) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<Order> result;
    
    auto stmt = prepare("SELECT * FROM orders WHERE status = ? ORDER BY created_at DESC");
    sqlite3_bind_text(stmt.get(), 1, status.c_str(), -1, SQLITE_STATIC);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

// ============================================================================
// OrderItemRepository
// ============================================================================

OrderItemRepository::OrderItemRepository(const std::string& dbPath)
    : SqliteRepository<OrderItem>(dbPath, "order_items") {}

std::string OrderItemRepository::createTableSql() const {
    return R"(
        CREATE TABLE IF NOT EXISTS order_items (
            id INTEGER PRIMARY KEY,
            order_id INTEGER NOT NULL,
            product_id INTEGER NOT NULL,
            batch_id INTEGER NOT NULL,
            quantity INTEGER NOT NULL,
            unit_price REAL NOT NULL,
            total_price REAL NOT NULL,
            FOREIGN KEY (order_id) REFERENCES orders(id),
            FOREIGN KEY (product_id) REFERENCES products(id),
            FOREIGN KEY (batch_id) REFERENCES batches(id)
        );
    )";
}

std::string OrderItemRepository::insertSql() const {
    return "INSERT INTO order_items (id, order_id, product_id, batch_id, quantity, unit_price, total_price) VALUES (?, ?, ?, ?, ?, ?, ?);";
}

std::string OrderItemRepository::updateSql() const {
    return "UPDATE order_items SET order_id=?, product_id=?, batch_id=?, quantity=?, unit_price=?, total_price=? WHERE id=?;";
}

void OrderItemRepository::bindInsert(sqlite3_stmt* stmt, const OrderItem& item, int id) const {
    sqlite3_bind_int(stmt, 1, id);
    sqlite3_bind_int(stmt, 2, item.orderId);
    sqlite3_bind_int(stmt, 3, item.productId);
    sqlite3_bind_int(stmt, 4, item.batchId);
    sqlite3_bind_int(stmt, 5, item.quantity);
    sqlite3_bind_double(stmt, 6, item.unitPrice);
    sqlite3_bind_double(stmt, 7, item.totalPrice);
}

void OrderItemRepository::bindUpdate(sqlite3_stmt* stmt, const OrderItem& item) const {
    sqlite3_bind_int(stmt, 1, item.orderId);
    sqlite3_bind_int(stmt, 2, item.productId);
    sqlite3_bind_int(stmt, 3, item.batchId);
    sqlite3_bind_int(stmt, 4, item.quantity);
    sqlite3_bind_double(stmt, 5, item.unitPrice);
    sqlite3_bind_double(stmt, 6, item.totalPrice);
}

OrderItem OrderItemRepository::rowToEntity(sqlite3_stmt* stmt) const {
    OrderItem oi;
    oi.setId(sqlite3_column_int(stmt, 0));
    oi.orderId = sqlite3_column_int(stmt, 1);
    oi.productId = sqlite3_column_int(stmt, 2);
    oi.batchId = sqlite3_column_int(stmt, 3);
    oi.quantity = sqlite3_column_int(stmt, 4);
    oi.unitPrice = sqlite3_column_double(stmt, 5);
    oi.totalPrice = sqlite3_column_double(stmt, 6);
    return oi;
}

int OrderItemRepository::getEntityId(const OrderItem& item) const { return item.id(); }
void OrderItemRepository::setEntityId(OrderItem& item, int id) const { item.setId(id); }

std::vector<std::string> OrderItemRepository::createIndexSql() const {
    return {
        "CREATE INDEX IF NOT EXISTS idx_order_items_order ON order_items(order_id);",
        "CREATE INDEX IF NOT EXISTS idx_order_items_product ON order_items(product_id);",
        "CREATE INDEX IF NOT EXISTS idx_order_items_batch ON order_items(batch_id);"
    };
}

std::vector<OrderItem> OrderItemRepository::findByOrder(int orderId) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<OrderItem> result;
    
    auto stmt = prepare("SELECT * FROM order_items WHERE order_id = ?");
    sqlite3_bind_int(stmt.get(), 1, orderId);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

// ============================================================================
// PrescriptionRepository
// ============================================================================

PrescriptionRepository::PrescriptionRepository(const std::string& dbPath)
    : SqliteRepository<Prescription>(dbPath, "prescriptions") {}

std::string PrescriptionRepository::createTableSql() const {
    return R"(
        CREATE TABLE IF NOT EXISTS prescriptions (
            id INTEGER PRIMARY KEY,
            customer_id INTEGER NOT NULL,
            order_id INTEGER,
            file_path TEXT NOT NULL,
            status TEXT NOT NULL DEFAULT 'pending',
            reviewer_id TEXT,
            decision_reason TEXT,
            created_at TEXT NOT NULL,
            reviewed_at TEXT
        );
    )";
}

std::string PrescriptionRepository::insertSql() const {
    return "INSERT INTO prescriptions (id, customer_id, order_id, file_path, status, reviewer_id, decision_reason, created_at, reviewed_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);";
}

std::string PrescriptionRepository::updateSql() const {
    return "UPDATE prescriptions SET customer_id=?, order_id=?, file_path=?, status=?, reviewer_id=?, decision_reason=?, created_at=?, reviewed_at=? WHERE id=?;";
}

void PrescriptionRepository::bindInsert(sqlite3_stmt* stmt, const Prescription& item, int id) const {
    sqlite3_bind_int(stmt, 1, id);
    sqlite3_bind_int(stmt, 2, item.customerId);
    if (item.orderId) sqlite3_bind_int(stmt, 3, item.orderId);
    else sqlite3_bind_null(stmt, 3);
    sqlite3_bind_text(stmt, 4, item.filePath.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, item.status.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 6, item.reviewerId);
    sqlite3_bind_text(stmt, 7, item.decisionReason.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 8, item.createdAt.c_str(), -1, SQLITE_STATIC);
    if (!item.reviewedAt.empty()) sqlite3_bind_text(stmt, 9, item.reviewedAt.c_str(), -1, SQLITE_STATIC);
    else sqlite3_bind_null(stmt, 9);
}

void PrescriptionRepository::bindUpdate(sqlite3_stmt* stmt, const Prescription& item) const {
    sqlite3_bind_int(stmt, 1, item.customerId);
    if (item.orderId) sqlite3_bind_int(stmt, 2, item.orderId);
    else sqlite3_bind_null(stmt, 2);
    sqlite3_bind_text(stmt, 3, item.filePath.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.status.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 5, item.reviewerId);
    sqlite3_bind_text(stmt, 6, item.decisionReason.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, item.createdAt.c_str(), -1, SQLITE_STATIC);
    if (!item.reviewedAt.empty()) sqlite3_bind_text(stmt, 8, item.reviewedAt.c_str(), -1, SQLITE_STATIC);
    else sqlite3_bind_null(stmt, 8);
}

Prescription PrescriptionRepository::rowToEntity(sqlite3_stmt* stmt) const {
    Prescription p;
    p.id = sqlite3_column_int(stmt, 0);
    p.customerId = sqlite3_column_int(stmt, 1);
    p.orderId = sqlite3_column_type(stmt, 2) == SQLITE_NULL ? 0 : sqlite3_column_int(stmt, 2);
    p.filePath = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    p.status = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    p.reviewerId = sqlite3_column_int(stmt, 5);
    p.decisionReason = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
    p.createdAt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
    p.reviewedAt = sqlite3_column_type(stmt, 8) == SQLITE_NULL ? "" : reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8));
    return p;
}

int PrescriptionRepository::getEntityId(const Prescription& item) const { return item.id; }
void PrescriptionRepository::setEntityId(Prescription& item, int id) const { item.id = id; }

std::vector<std::string> PrescriptionRepository::createIndexSql() const {
    return {
        "CREATE INDEX IF NOT EXISTS idx_prescriptions_customer ON prescriptions(customer_id);",
        "CREATE INDEX IF NOT EXISTS idx_prescriptions_status ON prescriptions(status);",
        "CREATE INDEX IF NOT EXISTS idx_prescriptions_order ON prescriptions(order_id);"
    };
}

std::vector<Prescription> PrescriptionRepository::findByCustomer(int customerId) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<Prescription> result;
    
    auto stmt = prepare("SELECT * FROM prescriptions WHERE customer_id = ? ORDER BY created_at DESC");
    sqlite3_bind_int(stmt.get(), 1, customerId);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

std::vector<Prescription> PrescriptionRepository::findByStatus(const std::string& status) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<Prescription> result;
    
    auto stmt = prepare("SELECT * FROM prescriptions WHERE status = ? ORDER BY created_at");
    sqlite3_bind_text(stmt.get(), 1, status.c_str(), -1, SQLITE_STATIC);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

// ============================================================================
// AddressRepository
// ============================================================================

AddressRepository::AddressRepository(const std::string& dbPath)
    : SqliteRepository<Address>(dbPath, "addresses") {}

std::string AddressRepository::createTableSql() const {
    return R"(
        CREATE TABLE IF NOT EXISTS addresses (
            id INTEGER PRIMARY KEY,
            customer_id INTEGER NOT NULL,
            label TEXT NOT NULL,
            street TEXT NOT NULL,
            city TEXT NOT NULL,
            state TEXT NOT NULL,
            postal_code TEXT NOT NULL,
            phone TEXT,
            is_default INTEGER DEFAULT 0,
            FOREIGN KEY (customer_id) REFERENCES users(id)
        );
    )";
}

std::string AddressRepository::insertSql() const {
    return "INSERT INTO addresses (id, customer_id, label, street, city, state, postal_code, phone, is_default) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);";
}

std::string AddressRepository::updateSql() const {
    return "UPDATE addresses SET customer_id=?, label=?, street=?, city=?, state=?, postal_code=?, phone=?, is_default=? WHERE id=?;";
}

void AddressRepository::bindInsert(sqlite3_stmt* stmt, const Address& item, int id) const {
    sqlite3_bind_int(stmt, 1, id);
    sqlite3_bind_int(stmt, 2, item.customerId);
    sqlite3_bind_text(stmt, 3, item.label.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.street.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, item.city.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, item.state.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, item.postalCode.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 8, item.phone.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 9, item.isDefault ? 1 : 0);
}

void AddressRepository::bindUpdate(sqlite3_stmt* stmt, const Address& item) const {
    sqlite3_bind_int(stmt, 1, item.customerId);
    sqlite3_bind_text(stmt, 2, item.label.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, item.street.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.city.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, item.state.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, item.postalCode.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, item.phone.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 8, item.isDefault ? 1 : 0);
}

Address AddressRepository::rowToEntity(sqlite3_stmt* stmt) const {
    Address a;
    a.id = sqlite3_column_int(stmt, 0);
    a.customerId = sqlite3_column_int(stmt, 1);
    a.label = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    a.street = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    a.city = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    a.state = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
    a.postalCode = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
    a.phone = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
    a.isDefault = sqlite3_column_int(stmt, 8) != 0;
    return a;
}

int AddressRepository::getEntityId(const Address& item) const { return item.id; }
void AddressRepository::setEntityId(Address& item, int id) const { item.id = id; }

std::vector<std::string> AddressRepository::createIndexSql() const {
    return {
        "CREATE INDEX IF NOT EXISTS idx_addresses_customer ON addresses(customer_id);",
        "CREATE INDEX IF NOT EXISTS idx_addresses_default ON addresses(customer_id, is_default);"
    };
}

std::vector<Address> AddressRepository::findByCustomer(int customerId) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<Address> result;
    
    auto stmt = prepare("SELECT * FROM addresses WHERE customer_id = ? ORDER BY is_default DESC, id");
    sqlite3_bind_int(stmt.get(), 1, customerId);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

std::optional<Address> AddressRepository::findDefault(int customerId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto stmt = prepare("SELECT * FROM addresses WHERE customer_id = ? AND is_default = 1");
    sqlite3_bind_int(stmt.get(), 1, customerId);
    
    if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        return rowToEntity(stmt.get());
    }
    return std::nullopt;
}

// ============================================================================
// NotificationRepository
// ============================================================================

NotificationRepository::NotificationRepository(const std::string& dbPath)
    : SqliteRepository<Notification>(dbPath, "notifications") {}

std::string NotificationRepository::createTableSql() const {
    return R"(
        CREATE TABLE IF NOT EXISTS notifications (
            id INTEGER PRIMARY KEY,
            user_id INTEGER NOT NULL,
            title TEXT NOT NULL,
            message TEXT NOT NULL,
            type TEXT NOT NULL,
            is_read INTEGER DEFAULT 0,
            created_at TEXT NOT NULL
        );
    )";
}

std::string NotificationRepository::insertSql() const {
    return "INSERT INTO notifications (id, user_id, title, message, type, is_read, created_at) VALUES (?, ?, ?, ?, ?, ?, ?);";
}

std::string NotificationRepository::updateSql() const {
    return "UPDATE notifications SET user_id=?, title=?, message=?, type=?, is_read=?, created_at=? WHERE id=?;";
}

void NotificationRepository::bindInsert(sqlite3_stmt* stmt, const Notification& item, int id) const {
    sqlite3_bind_int(stmt, 1, id);
    sqlite3_bind_int(stmt, 2, item.userId);
    sqlite3_bind_text(stmt, 3, item.title.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.message.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, item.type.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 6, item.isRead ? 1 : 0);
    sqlite3_bind_text(stmt, 7, item.createdAt.c_str(), -1, SQLITE_STATIC);
}

void NotificationRepository::bindUpdate(sqlite3_stmt* stmt, const Notification& item) const {
    sqlite3_bind_int(stmt, 1, item.userId);
    sqlite3_bind_text(stmt, 2, item.title.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, item.message.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.type.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 5, item.isRead ? 1 : 0);
    sqlite3_bind_text(stmt, 6, item.createdAt.c_str(), -1, SQLITE_STATIC);
}

Notification NotificationRepository::rowToEntity(sqlite3_stmt* stmt) const {
    Notification n;
    n.id = sqlite3_column_int(stmt, 0);
    n.userId = sqlite3_column_int(stmt, 1);
    n.title = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    n.message = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    n.type = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    n.isRead = sqlite3_column_int(stmt, 5) != 0;
    n.createdAt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
    return n;
}

int NotificationRepository::getEntityId(const Notification& item) const { return item.id; }
void NotificationRepository::setEntityId(Notification& item, int id) const { item.id = id; }

std::vector<std::string> NotificationRepository::createIndexSql() const {
    return {
        "CREATE INDEX IF NOT EXISTS idx_notifications_user ON notifications(user_id);",
        "CREATE INDEX IF NOT EXISTS idx_notifications_read ON notifications(user_id, is_read);",
        "CREATE INDEX IF NOT EXISTS idx_notifications_created ON notifications(created_at);"
    };
}

std::vector<Notification> NotificationRepository::findByUser(int userId, bool unreadOnly) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<Notification> result;
    
    std::string sql = "SELECT * FROM notifications WHERE user_id = ?";
    if (unreadOnly) sql += " AND is_read = 0";
    sql += " ORDER BY created_at DESC";
    
    auto stmt = prepare(sql);
    sqlite3_bind_int(stmt.get(), 1, userId);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

bool NotificationRepository::markAsRead(int id) {
    return transaction([&]() {
        auto stmt = prepare("UPDATE notifications SET is_read = 1 WHERE id = ?");
        sqlite3_bind_int(stmt.get(), 1, id);
        return sqlite3_step(stmt.get()) == SQLITE_DONE && sqlite3_changes(db) > 0;
    });
}

// ============================================================================
// AuditLogRepository
// ============================================================================

AuditLogRepository::AuditLogRepository(const std::string& dbPath)
    : SqliteRepository<AuditLog>(dbPath, "audit_logs") {}

std::string AuditLogRepository::createTableSql() const {
    return R"(
        CREATE TABLE IF NOT EXISTS audit_logs (
            id INTEGER PRIMARY KEY,
            user_id INTEGER NOT NULL,
            action TEXT NOT NULL,
            entity_type TEXT NOT NULL,
            entity_id INTEGER NOT NULL,
            details TEXT,
            created_at TEXT NOT NULL
        );
    )";
}

std::string AuditLogRepository::insertSql() const {
    return "INSERT INTO audit_logs (id, user_id, action, entity_type, entity_id, details, created_at) VALUES (?, ?, ?, ?, ?, ?, ?);";
}

std::string AuditLogRepository::updateSql() const {
    return "UPDATE audit_logs SET user_id=?, action=?, entity_type=?, entity_id=?, details=?, created_at=? WHERE id=?;";
}

void AuditLogRepository::bindInsert(sqlite3_stmt* stmt, const AuditLog& item, int id) const {
    sqlite3_bind_int(stmt, 1, id);
    sqlite3_bind_int(stmt, 2, item.userId);
    sqlite3_bind_text(stmt, 3, item.action.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.entityType.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 5, item.entityId);
    sqlite3_bind_text(stmt, 6, item.details.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, item.createdAt.c_str(), -1, SQLITE_STATIC);
}

void AuditLogRepository::bindUpdate(sqlite3_stmt* stmt, const AuditLog& item) const {
    sqlite3_bind_int(stmt, 1, item.userId);
    sqlite3_bind_text(stmt, 2, item.action.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, item.entityType.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 4, item.entityId);
    sqlite3_bind_text(stmt, 5, item.details.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, item.createdAt.c_str(), -1, SQLITE_STATIC);
}

AuditLog AuditLogRepository::rowToEntity(sqlite3_stmt* stmt) const {
    AuditLog a;
    a.id = sqlite3_column_int(stmt, 0);
    a.userId = sqlite3_column_int(stmt, 1);
    a.action = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    a.entityType = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    a.entityId = sqlite3_column_int(stmt, 4);
    a.details = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
    a.createdAt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
    return a;
}

int AuditLogRepository::getEntityId(const AuditLog& item) const { return item.id; }
void AuditLogRepository::setEntityId(AuditLog& item, int id) const { item.id = id; }

std::vector<std::string> AuditLogRepository::createIndexSql() const {
    return {
        "CREATE INDEX IF NOT EXISTS idx_audit_user ON audit_logs(user_id);",
        "CREATE INDEX IF NOT EXISTS idx_audit_entity ON audit_logs(entity_type, entity_id);",
        "CREATE INDEX IF NOT EXISTS idx_audit_created ON audit_logs(created_at);",
        "CREATE INDEX IF NOT EXISTS idx_audit_action ON audit_logs(action);"
    };
}

std::vector<AuditLog> AuditLogRepository::findByUser(int userId) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<AuditLog> result;
    
    auto stmt = prepare("SELECT * FROM audit_logs WHERE user_id = ? ORDER BY created_at DESC LIMIT 1000");
    sqlite3_bind_int(stmt.get(), 1, userId);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

std::vector<AuditLog> AuditLogRepository::findByEntity(const std::string& entityType, int entityId) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<AuditLog> result;
    
    auto stmt = prepare("SELECT * FROM audit_logs WHERE entity_type = ? AND entity_id = ? ORDER BY created_at DESC");
    sqlite3_bind_text(stmt.get(), 1, entityType.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt.get(), 2, entityId);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

std::vector<AuditLog> AuditLogRepository::findByDateRange(const std::string& from, const std::string& to) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<AuditLog> result;
    
    auto stmt = prepare("SELECT * FROM audit_logs WHERE created_at BETWEEN ? AND ? ORDER BY created_at DESC");
    sqlite3_bind_text(stmt.get(), 1, from.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt.get(), 2, to.c_str(), -1, SQLITE_STATIC);
    
    while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        result.push_back(rowToEntity(stmt.get()));
    }
    return result;
}

// ============================================================================
// SupplierRepository
// ============================================================================

SupplierRepository::SupplierRepository(const std::string& dbPath)
    : SqliteRepository<Supplier>(dbPath, "suppliers") {}

std::string SupplierRepository::createTableSql() const {
    return R"(
        CREATE TABLE IF NOT EXISTS suppliers (
            id INTEGER PRIMARY KEY,
            name TEXT NOT NULL,
            contact_person TEXT,
            phone TEXT,
            email TEXT,
            address TEXT
        );
    )";
}

std::string SupplierRepository::insertSql() const {
    return "INSERT INTO suppliers (id, name, contact_person, phone, email, address) VALUES (?, ?, ?, ?, ?, ?);";
}

std::string SupplierRepository::updateSql() const {
    return "UPDATE suppliers SET name=?, contact_person=?, phone=?, email=?, address=? WHERE id=?;";
}

void SupplierRepository::bindInsert(sqlite3_stmt* stmt, const Supplier& item, int id) const {
    sqlite3_bind_int(stmt, 1, id);
    sqlite3_bind_text(stmt, 2, item.name.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, item.contactPerson.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.phone.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, item.email.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, item.address.c_str(), -1, SQLITE_STATIC);
}

void SupplierRepository::bindUpdate(sqlite3_stmt* stmt, const Supplier& item) const {
    sqlite3_bind_text(stmt, 1, item.name.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, item.contactPerson.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, item.phone.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.email.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, item.address.c_str(), -1, SQLITE_STATIC);
}

Supplier SupplierRepository::rowToEntity(sqlite3_stmt* stmt) const {
    Supplier s;
    s.id = sqlite3_column_int(stmt, 0);
    s.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    s.contactPerson = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    s.phone = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    s.email = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    s.address = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
    return s;
}

int SupplierRepository::getEntityId(const Supplier& item) const { return item.id; }
void SupplierRepository::setEntityId(Supplier& item, int id) const { item.id = id; }

std::vector<std::string> SupplierRepository::createIndexSql() const {
    return {
        "CREATE INDEX IF NOT EXISTS idx_suppliers_name ON suppliers(name);"
    };
}

// ============================================================================
// PurchaseOrder & PurchaseOrderItem (minimal implementations)
// ============================================================================

struct PurchaseOrder {
    int id;
    int supplierId;
    std::string status;
    double totalAmount;
    std::string createdAt;
    std::string expectedDate;
};

struct PurchaseOrderItem {
    int id;
    int orderId;
    int productId;
    int quantity;
    double unitPrice;
    int receivedQuantity;
};

class PurchaseOrderRepository : public SqliteRepository<PurchaseOrder> {
public:
    PurchaseOrderRepository(const std::string& dbPath)
        : SqliteRepository<PurchaseOrder>(dbPath, "purchase_orders") {}
    
    std::vector<PurchaseOrder> findByStatus(const std::string& status) {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<PurchaseOrder> result;
        auto stmt = prepare("SELECT * FROM purchase_orders WHERE status = ? ORDER BY created_at DESC");
        sqlite3_bind_text(stmt.get(), 1, status.c_str(), -1, SQLITE_STATIC);
        while (sqlite3_step(stmt.get()) == SQLITE_ROW) result.push_back(rowToEntity(stmt.get()));
        return result;
    }
    
    std::vector<PurchaseOrder> findBySupplier(int supplierId) {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<PurchaseOrder> result;
        auto stmt = prepare("SELECT * FROM purchase_orders WHERE supplier_id = ? ORDER BY created_at DESC");
        sqlite3_bind_int(stmt.get(), 1, supplierId);
        while (sqlite3_step(stmt.get()) == SQLITE_ROW) result.push_back(rowToEntity(stmt.get()));
        return result;
    }
    
protected:
    std::string createTableSql() const override {
        return R"(
            CREATE TABLE IF NOT EXISTS purchase_orders (
                id INTEGER PRIMARY KEY,
                supplier_id INTEGER NOT NULL,
                status TEXT NOT NULL DEFAULT 'pending',
                total_amount REAL NOT NULL,
                created_at TEXT NOT NULL,
                expected_date TEXT,
                FOREIGN KEY (supplier_id) REFERENCES suppliers(id)
            );
        )";
    }
    std::string insertSql() const override {
        return "INSERT INTO purchase_orders (id, supplier_id, status, total_amount, created_at, expected_date) VALUES (?, ?, ?, ?, ?, ?);";
    }
    std::string updateSql() const override {
        return "UPDATE purchase_orders SET supplier_id=?, status=?, total_amount=?, created_at=?, expected_date=? WHERE id=?;";
    }
    void bindInsert(sqlite3_stmt* stmt, const PurchaseOrder& item, int id) const override {
        sqlite3_bind_int(stmt, 1, id);
        sqlite3_bind_int(stmt, 2, item.supplierId);
        sqlite3_bind_text(stmt, 3, item.status.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_double(stmt, 4, item.totalAmount);
        sqlite3_bind_text(stmt, 5, item.createdAt.c_str(), -1, SQLITE_STATIC);
        if (!item.expectedDate.empty()) sqlite3_bind_text(stmt, 6, item.expectedDate.c_str(), -1, SQLITE_STATIC);
        else sqlite3_bind_null(stmt, 6);
    }
    void bindUpdate(sqlite3_stmt* stmt, const PurchaseOrder& item) const override {
        sqlite3_bind_int(stmt, 1, item.supplierId);
        sqlite3_bind_text(stmt, 2, item.status.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_double(stmt, 3, item.totalAmount);
        sqlite3_bind_text(stmt, 4, item.createdAt.c_str(), -1, SQLITE_STATIC);
        if (!item.expectedDate.empty()) sqlite3_bind_text(stmt, 5, item.expectedDate.c_str(), -1, SQLITE_STATIC);
        else sqlite3_bind_null(stmt, 5);
    }
    PurchaseOrder rowToEntity(sqlite3_stmt* stmt) const override {
        PurchaseOrder o;
        o.id = sqlite3_column_int(stmt, 0);
        o.supplierId = sqlite3_column_int(stmt, 1);
        o.status = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        o.totalAmount = sqlite3_column_double(stmt, 3);
        o.createdAt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        o.expectedDate = sqlite3_column_type(stmt, 5) == SQLITE_NULL ? "" : reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        return o;
    }
    int getEntityId(const PurchaseOrder& item) const override { return item.id; }
    void setEntityId(PurchaseOrder& item, int id) const override { item.id = id; }
    std::vector<std::string> createIndexSql() const override {
        return {
            "CREATE INDEX IF NOT EXISTS idx_po_supplier ON purchase_orders(supplier_id);",
            "CREATE INDEX IF NOT EXISTS idx_po_status ON purchase_orders(status);"
        };
    }
};

class PurchaseOrderItemRepository : public SqliteRepository<PurchaseOrderItem> {
public:
    PurchaseOrderItemRepository(const std::string& dbPath)
        : SqliteRepository<PurchaseOrderItem>(dbPath, "purchase_order_items") {}
    
    std::vector<PurchaseOrderItem> findByOrder(int orderId) {
        std::lock_guard<std::mutex> lock(mutex);
        std::vector<PurchaseOrderItem> result;
        auto stmt = prepare("SELECT * FROM purchase_order_items WHERE order_id = ?");
        sqlite3_bind_int(stmt.get(), 1, orderId);
        while (sqlite3_step(stmt.get()) == SQLITE_ROW) result.push_back(rowToEntity(stmt.get()));
        return result;
    }
    
protected:
    std::string createTableSql() const override {
        return R"(
            CREATE TABLE IF NOT EXISTS purchase_order_items (
                id INTEGER PRIMARY KEY,
                order_id INTEGER NOT NULL,
                product_id INTEGER NOT NULL,
                quantity INTEGER NOT NULL,
                unit_price REAL NOT NULL,
                received_quantity INTEGER DEFAULT 0,
                FOREIGN KEY (order_id) REFERENCES purchase_orders(id),
                FOREIGN KEY (product_id) REFERENCES products(id)
            );
        )";
    }
    std::string insertSql() const override {
        return "INSERT INTO purchase_order_items (id, order_id, product_id, quantity, unit_price, received_quantity) VALUES (?, ?, ?, ?, ?, ?);";
    }
    std::string updateSql() const override {
        return "UPDATE purchase_order_items SET order_id=?, product_id=?, quantity=?, unit_price=?, received_quantity=? WHERE id=?;";
    }
    void bindInsert(sqlite3_stmt* stmt, const PurchaseOrderItem& item, int id) const override {
        sqlite3_bind_int(stmt, 1, id);
        sqlite3_bind_int(stmt, 2, item.orderId);
        sqlite3_bind_int(stmt, 3, item.productId);
        sqlite3_bind_int(stmt, 4, item.quantity);
        sqlite3_bind_double(stmt, 5, item.unitPrice);
        sqlite3_bind_int(stmt, 6, item.receivedQuantity);
    }
    void bindUpdate(sqlite3_stmt* stmt, const PurchaseOrderItem& item) const override {
        sqlite3_bind_int(stmt, 1, item.orderId);
        sqlite3_bind_int(stmt, 2, item.productId);
        sqlite3_bind_int(stmt, 3, item.quantity);
        sqlite3_bind_double(stmt, 4, item.unitPrice);
        sqlite3_bind_int(stmt, 5, item.receivedQuantity);
    }
    PurchaseOrderItem rowToEntity(sqlite3_stmt* stmt) const override {
        PurchaseOrderItem i;
        i.id = sqlite3_column_int(stmt, 0);
        i.orderId = sqlite3_column_int(stmt, 1);
        i.productId = sqlite3_column_int(stmt, 2);
        i.quantity = sqlite3_column_int(stmt, 3);
        i.unitPrice = sqlite3_column_double(stmt, 4);
        i.receivedQuantity = sqlite3_column_int(stmt, 5);
        return i;
    }
    int getEntityId(const PurchaseOrderItem& item) const override { return item.id; }
    void setEntityId(PurchaseOrderItem& item, int id) const override { item.id = id; }
    std::vector<std::string> createIndexSql() const override {
        return {
            "CREATE INDEX IF NOT EXISTS idx_poi_order ON purchase_order_items(order_id);",
            "CREATE INDEX IF NOT EXISTS idx_poi_product ON purchase_order_items(product_id);"
        };
    }
};

// ============================================================================
// MedicineDetailRepository
// ============================================================================

MedicineDetailRepository::MedicineDetailRepository(const std::string& dbPath)
    : SqliteRepository<MedicineDetail>(dbPath, "medicine_details") {}

std::string MedicineDetailRepository::createTableSql() const {
    return R"(
        CREATE TABLE IF NOT EXISTS medicine_details (
            product_id INTEGER PRIMARY KEY,
            generic_name TEXT,
            therapeutic_class TEXT,
            side_effects TEXT,
            storage_instructions TEXT,
            FOREIGN KEY (product_id) REFERENCES products(id)
        );
    )";
}

std::string MedicineDetailRepository::insertSql() const {
    return "INSERT INTO medicine_details (product_id, generic_name, therapeutic_class, side_effects, storage_instructions) VALUES (?, ?, ?, ?, ?);";
}

std::string MedicineDetailRepository::updateSql() const {
    return "UPDATE medicine_details SET generic_name=?, therapeutic_class=?, side_effects=?, storage_instructions=? WHERE product_id=?;";
}

void MedicineDetailRepository::bindInsert(sqlite3_stmt* stmt, const MedicineDetail& item, int id) const {
    sqlite3_bind_int(stmt, 1, item.productId);
    sqlite3_bind_text(stmt, 2, item.genericName.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, item.therapeuticClass.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.sideEffects.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, item.storageInstructions.c_str(), -1, SQLITE_STATIC);
}

void MedicineDetailRepository::bindUpdate(sqlite3_stmt* stmt, const MedicineDetail& item) const {
    sqlite3_bind_text(stmt, 1, item.genericName.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, item.therapeuticClass.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, item.sideEffects.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.storageInstructions.c_str(), -1, SQLITE_STATIC);
}

MedicineDetail MedicineDetailRepository::rowToEntity(sqlite3_stmt* stmt) const {
    MedicineDetail m;
    m.productId = sqlite3_column_int(stmt, 0);
    m.genericName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    m.therapeuticClass = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    m.sideEffects = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    m.storageInstructions = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    return m;
}

int MedicineDetailRepository::getEntityId(const MedicineDetail& item) const { return item.productId; }
void MedicineDetailRepository::setEntityId(MedicineDetail& item, int id) const { item.productId = id; }

std::optional<MedicineDetail> MedicineDetailRepository::findByProduct(int productId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = cache.find(productId);
    if (it != cache.end()) return it->second;
    
    auto stmt = prepare("SELECT * FROM medicine_details WHERE product_id = ?");
    sqlite3_bind_int(stmt.get(), 1, productId);
    
    if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        MedicineDetail m = rowToEntity(stmt.get());
        cache[productId] = m;
        return m;
    }
    return std::nullopt;
}

// ============================================================================
// HealthcareDetailRepository
// ============================================================================

HealthcareDetailRepository::HealthcareDetailRepository(const std::string& dbPath)
    : SqliteRepository<HealthcareDetail>(dbPath, "healthcare_details") {}

std::string HealthcareDetailRepository::createTableSql() const {
    return R"(
        CREATE TABLE IF NOT EXISTS healthcare_details (
            product_id INTEGER PRIMARY KEY,
            subcategory TEXT,
            usage_instructions TEXT,
            warranty_period TEXT,
            FOREIGN KEY (product_id) REFERENCES products(id)
        );
    )";
}

std::string HealthcareDetailRepository::insertSql() const {
    return "INSERT INTO healthcare_details (product_id, subcategory, usage_instructions, warranty_period) VALUES (?, ?, ?, ?);";
}

std::string HealthcareDetailRepository::updateSql() const {
    return "UPDATE healthcare_details SET subcategory=?, usage_instructions=?, warranty_period=? WHERE product_id=?;";
}

void HealthcareDetailRepository::bindInsert(sqlite3_stmt* stmt, const HealthcareDetail& item, int id) const {
    sqlite3_bind_int(stmt, 1, item.productId);
    sqlite3_bind_text(stmt, 2, item.subcategory.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, item.usageInstructions.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, item.warrantyPeriod.c_str(), -1, SQLITE_STATIC);
}

void HealthcareDetailRepository::bindUpdate(sqlite3_stmt* stmt, const HealthcareDetail& item) const {
    sqlite3_bind_text(stmt, 1, item.subcategory.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, item.usageInstructions.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, item.warrantyPeriod.c_str(), -1, SQLITE_STATIC);
}

HealthcareDetail HealthcareDetailRepository::rowToEntity(sqlite3_stmt* stmt) const {
    HealthcareDetail h;
    h.productId = sqlite3_column_int(stmt, 0);
    h.subcategory = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    h.usageInstructions = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    h.warrantyPeriod = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    return h;
}

int HealthcareDetailRepository::getEntityId(const HealthcareDetail& item) const { return item.productId; }
void HealthcareDetailRepository::setEntityId(HealthcareDetail& item, int id) const { item.productId = id; }

std::optional<HealthcareDetail> HealthcareDetailRepository::findByProduct(int productId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = cache.find(productId);
    if (it != cache.end()) return it->second;
    
    auto stmt = prepare("SELECT * FROM healthcare_details WHERE product_id = ?");
    sqlite3_bind_int(stmt.get(), 1, productId);
    
    if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
        HealthcareDetail h = rowToEntity(stmt.get());
        cache[productId] = h;
        return h;
    }
    return std::nullopt;
}
