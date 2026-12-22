#include "repositories/sqlite_repositories.h"

namespace {

User mapUser(const SqliteStmt& stmt) {
    User u;
    u.setId(stmt.colInt(0));
    u.email = stmt.colText(1);
    u.passwordHash = stmt.colText(2);
    u.role = stringToRole(stmt.colText(3));
    u.fullName = stmt.colText(4);
    u.phone = stmt.colText(5);
    u.createdAt = stmt.colText(6);
    return u;
}

Product mapProduct(const SqliteStmt& stmt) {
    Product p;
    p.setId(stmt.colInt(0));
    p.name = stmt.colText(1);
    p.brand = stmt.colText(2);
    p.category = stringToCategory(stmt.colText(3));
    p.manufacturer = stmt.colText(4);
    p.strength = stmt.colText(5);
    p.dosageForm = stmt.colText(6);
    p.prescriptionRequired = stmt.colInt(7) != 0;
    p.description = stmt.colText(8);
    p.imageUrl = stmt.colText(9);
    // Beneficiary information fields
    p.whereToUse = stmt.colText(10);
    p.howWhenToUse = stmt.colText(11);
    p.safeAgeGroup = stmt.colText(12);
    p.restrictedAgeGroup = stmt.colText(13);
    p.restrictionLevel = stmt.colText(14);
    p.suitableFor = stmt.colText(15);
    p.contraindications = stmt.colText(16);
    p.pregnancyCategory = stmt.colText(17);
    p.lactationSafety = stmt.colText(18);
    p.renalImpairment = stmt.colText(19);
    p.hepaticImpairment = stmt.colText(20);
    p.drugInteractions = stmt.colText(21);
    p.sideEffects = stmt.colText(22);
    p.storageInstructions = stmt.colText(23);
    p.isArchived = stmt.colInt(24) != 0;
    p.createdAt = stmt.colText(25);
    return p;
}

Batch mapBatch(const SqliteStmt& stmt) {
    Batch b;
    b.setId(stmt.colInt(0));
    b.productId = stmt.colInt(1);
    b.manufacturingDate = stmt.colText(2);
    b.expiryDate = stmt.colText(3);
    b.purchasePrice = stmt.colDouble(4);
    b.sellingPrice = stmt.colDouble(5);
    b.physicalQuantity = stmt.colInt(6);
    b.reservedQuantity = stmt.colInt(7);
    b.blockedQuantity = stmt.colInt(8);
    b.supplierId = stmt.colInt(9);
    b.isExpired = stmt.colInt(10) != 0;
    b.isBlocked = stmt.colInt(11) != 0;
    return b;
}

Order mapOrder(const SqliteStmt& stmt) {
    Order o;
    o.setId(stmt.colInt(0));
    o.customerId = stmt.colInt(1);
    o.status = stmt.colText(2);
    o.totalAmount = stmt.colDouble(3);
    o.paymentStatus = stmt.colText(4);
    o.createdAt = stmt.colText(5);
    o.updatedAt = stmt.colText(6);
    o.deliveryAddress = stmt.colText(7);
    return o;
}

OrderItem mapOrderItem(const SqliteStmt& stmt) {
    OrderItem oi;
    oi.setId(stmt.colInt(0));
    oi.orderId = stmt.colInt(1);
    oi.productId = stmt.colInt(2);
    oi.batchId = stmt.colInt(3);
    oi.quantity = stmt.colInt(4);
    oi.unitPrice = stmt.colDouble(5);
    oi.totalPrice = stmt.colDouble(6);
    return oi;
}

Address mapAddress(const SqliteStmt& stmt) {
    Address a;
    a.id = stmt.colInt(0);
    a.customerId = stmt.colInt(1);
    a.label = stmt.colText(2);
    a.street = stmt.colText(3);
    a.city = stmt.colText(4);
    a.state = stmt.colText(5);
    a.postalCode = stmt.colText(6);
    a.phone = stmt.colText(7);
    a.isDefault = stmt.colInt(8) != 0;
    return a;
}

} // namespace

// ---------------- SqliteUserRepository ----------------

std::optional<User> SqliteUserRepository::findById(int id) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, email, password_hash, role, full_name, phone, created_at FROM users WHERE id = ?;");
    stmt.bindInt(1, id);
    if (stmt.step()) return mapUser(stmt);
    return std::nullopt;
}

std::optional<User> SqliteUserRepository::findByEmail(const std::string& email) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, email, password_hash, role, full_name, phone, created_at FROM users WHERE email = ?;");
    stmt.bindText(1, email);
    if (stmt.step()) return mapUser(stmt);
    return std::nullopt;
}

bool SqliteUserRepository::emailExists(const std::string& email) {
    return findByEmail(email).has_value();
}

std::vector<User> SqliteUserRepository::findAll() {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, email, password_hash, role, full_name, phone, created_at FROM users ORDER BY id ASC;");
    std::vector<User> result;
    while (stmt.step()) result.push_back(mapUser(stmt));
    return result;
}

int SqliteUserRepository::create(User item) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "INSERT INTO users(email, password_hash, role, full_name, phone, created_at) VALUES(?, ?, ?, ?, ?, ?);");
    stmt.bindText(1, item.email);
    stmt.bindText(2, item.passwordHash);
    stmt.bindText(3, roleToString(item.role));
    stmt.bindText(4, item.fullName);
    stmt.bindText(5, item.phone);
    stmt.bindText(6, item.createdAt);
    stmt.exec();
    return db.lastInsertRowId();
}

bool SqliteUserRepository::update(int id, const User& item) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "UPDATE users SET email = ?, password_hash = ?, role = ?, full_name = ?, phone = ? WHERE id = ?;");
    stmt.bindText(1, item.email);
    stmt.bindText(2, item.passwordHash);
    stmt.bindText(3, roleToString(item.role));
    stmt.bindText(4, item.fullName);
    stmt.bindText(5, item.phone);
    stmt.bindInt(6, id);
    stmt.exec();
    return db.changes() > 0;
}

bool SqliteUserRepository::remove(int id) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(), "DELETE FROM users WHERE id = ?;");
    stmt.bindInt(1, id);
    stmt.exec();
    return db.changes() > 0;
}

// ---------------- SqliteSessionRepository ----------------

void SqliteSessionRepository::saveSession(const std::string& token, int userId, const std::string& createdAt) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "INSERT OR REPLACE INTO sessions(token, user_id, created_at) VALUES(?, ?, ?);");
    stmt.bindText(1, token);
    stmt.bindInt(2, userId);
    stmt.bindText(3, createdAt);
    stmt.exec();
}

std::optional<int> SqliteSessionRepository::findUserIdByToken(const std::string& token) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(), "SELECT user_id FROM sessions WHERE token = ?;");
    stmt.bindText(1, token);
    if (stmt.step()) return stmt.colInt(0);
    return std::nullopt;
}

void SqliteSessionRepository::deleteSession(const std::string& token) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(), "DELETE FROM sessions WHERE token = ?;");
    stmt.bindText(1, token);
    stmt.exec();
}

// ---------------- SqliteProductRepository ----------------

std::optional<Product> SqliteProductRepository::findById(int id) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, name, brand, category, manufacturer, strength, dosage_form, "
        "prescription_required, description, image_url, where_to_use, how_when_to_use, "
        "safe_age_group, restricted_age_group, restriction_level, "
        "suitable_for, contraindications, pregnancy_category, lactation_safety, "
        "renal_impairment, hepatic_impairment, drug_interactions, side_effects, storage_instructions, "
        "is_archived, created_at "
        "FROM products WHERE id = ?;");
    stmt.bindInt(1, id);
    if (stmt.step()) return mapProduct(stmt);
    return std::nullopt;
}

std::vector<Product> SqliteProductRepository::findAll() {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, name, brand, category, manufacturer, strength, dosage_form, "
        "prescription_required, description, image_url, where_to_use, how_when_to_use, "
        "safe_age_group, restricted_age_group, restriction_level, "
        "suitable_for, contraindications, pregnancy_category, lactation_safety, "
        "renal_impairment, hepatic_impairment, drug_interactions, side_effects, storage_instructions, "
        "is_archived, created_at "
        "FROM products ORDER BY id ASC;");
    std::vector<Product> result;
    while (stmt.step()) result.push_back(mapProduct(stmt));
    return result;
}

std::vector<Product> SqliteProductRepository::findByCategory(ProductCategory category) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, name, brand, category, manufacturer, strength, dosage_form, "
        "prescription_required, description, image_url, where_to_use, how_when_to_use, "
        "safe_age_group, restricted_age_group, restriction_level, "
        "suitable_for, contraindications, pregnancy_category, lactation_safety, "
        "renal_impairment, hepatic_impairment, drug_interactions, side_effects, storage_instructions, "
        "is_archived, created_at "
        "FROM products WHERE category = ? AND is_archived = 0 ORDER BY id ASC;");
    stmt.bindText(1, categoryToString(category));
    std::vector<Product> result;
    while (stmt.step()) result.push_back(mapProduct(stmt));
    return result;
}

std::vector<Product> SqliteProductRepository::findArchived() {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, name, brand, category, manufacturer, strength, dosage_form, "
        "prescription_required, description, image_url, where_to_use, how_when_to_use, "
        "safe_age_group, restricted_age_group, restriction_level, "
        "suitable_for, contraindications, pregnancy_category, lactation_safety, "
        "renal_impairment, hepatic_impairment, drug_interactions, side_effects, storage_instructions, "
        "is_archived, created_at "
        "FROM products WHERE is_archived = 1 ORDER BY id ASC;");
    std::vector<Product> result;
    while (stmt.step()) result.push_back(mapProduct(stmt));
    return result;
}

bool SqliteProductRepository::existsByNameAndBrand(const std::string& name, const std::string& brand) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(), "SELECT 1 FROM products WHERE name = ? AND brand = ? LIMIT 1;");
    stmt.bindText(1, name);
    stmt.bindText(2, brand);
    return stmt.step();
}

int SqliteProductRepository::create(Product item) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "INSERT INTO products(name, brand, category, manufacturer, strength, dosage_form, "
        "prescription_required, description, image_url, where_to_use, how_when_to_use, "
        "safe_age_group, restricted_age_group, restriction_level, "
        "suitable_for, contraindications, pregnancy_category, lactation_safety, "
        "renal_impairment, hepatic_impairment, drug_interactions, side_effects, storage_instructions, "
        "is_archived, created_at) "
        "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);");
    stmt.bindText(1, item.name);
    stmt.bindText(2, item.brand);
    stmt.bindText(3, categoryToString(item.category));
    stmt.bindText(4, item.manufacturer);
    stmt.bindText(5, item.strength);
    stmt.bindText(6, item.dosageForm);
    stmt.bindInt(7, item.prescriptionRequired ? 1 : 0);
    stmt.bindText(8, item.description);
    stmt.bindText(9, item.imageUrl);
    stmt.bindText(10, item.whereToUse);
    stmt.bindText(11, item.howWhenToUse);
    stmt.bindText(12, item.safeAgeGroup);
    stmt.bindText(13, item.restrictedAgeGroup);
    stmt.bindText(14, item.restrictionLevel.empty() ? (item.prescriptionRequired ? "rx" : "otc") : item.restrictionLevel);
    stmt.bindText(15, item.suitableFor);
    stmt.bindText(16, item.contraindications);
    stmt.bindText(17, item.pregnancyCategory);
    stmt.bindText(18, item.lactationSafety);
    stmt.bindText(19, item.renalImpairment);
    stmt.bindText(20, item.hepaticImpairment);
    stmt.bindText(21, item.drugInteractions);
    stmt.bindText(22, item.sideEffects);
    stmt.bindText(23, item.storageInstructions);
    stmt.bindInt(24, item.isArchived ? 1 : 0);
    stmt.bindText(25, item.createdAt);
    stmt.exec();
    return db.lastInsertRowId();
}

bool SqliteProductRepository::update(int id, const Product& item) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "UPDATE products SET name = ?, brand = ?, category = ?, manufacturer = ?, "
        "strength = ?, dosage_form = ?, prescription_required = ?, description = ?, "
        "image_url = ?, where_to_use = ?, how_when_to_use = ?, safe_age_group = ?, "
        "restricted_age_group = ?, restriction_level = ?, "
        "suitable_for = ?, contraindications = ?, pregnancy_category = ?, lactation_safety = ?, "
        "renal_impairment = ?, hepatic_impairment = ?, drug_interactions = ?, side_effects = ?, storage_instructions = ?, "
        "is_archived = ? WHERE id = ?;");
    stmt.bindText(1, item.name);
    stmt.bindText(2, item.brand);
    stmt.bindText(3, categoryToString(item.category));
    stmt.bindText(4, item.manufacturer);
    stmt.bindText(5, item.strength);
    stmt.bindText(6, item.dosageForm);
    stmt.bindInt(7, item.prescriptionRequired ? 1 : 0);
    stmt.bindText(8, item.description);
    stmt.bindText(9, item.imageUrl);
    stmt.bindText(10, item.whereToUse);
    stmt.bindText(11, item.howWhenToUse);
    stmt.bindText(12, item.safeAgeGroup);
    stmt.bindText(13, item.restrictedAgeGroup);
    stmt.bindText(14, item.restrictionLevel.empty() ? (item.prescriptionRequired ? "rx" : "otc") : item.restrictionLevel);
    stmt.bindText(15, item.suitableFor);
    stmt.bindText(16, item.contraindications);
    stmt.bindText(17, item.pregnancyCategory);
    stmt.bindText(18, item.lactationSafety);
    stmt.bindText(19, item.renalImpairment);
    stmt.bindText(20, item.hepaticImpairment);
    stmt.bindText(21, item.drugInteractions);
    stmt.bindText(22, item.sideEffects);
    stmt.bindText(23, item.storageInstructions);
    stmt.bindInt(24, item.isArchived ? 1 : 0);
    stmt.bindInt(25, id);
    stmt.exec();
    return db.changes() > 0;
}

bool SqliteProductRepository::remove(int id) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(), "DELETE FROM products WHERE id = ?;");
    stmt.bindInt(1, id);
    stmt.exec();
    return db.changes() > 0;
}

// ---------------- SqliteBatchRepository ----------------

std::optional<Batch> SqliteBatchRepository::findById(int id) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, product_id, manufacturing_date, expiry_date, purchase_price, selling_price, "
        "physical_quantity, reserved_quantity, blocked_quantity, supplier_id, is_expired, is_blocked "
        "FROM batches WHERE id = ?;");
    stmt.bindInt(1, id);
    if (stmt.step()) return mapBatch(stmt);
    return std::nullopt;
}

std::vector<Batch> SqliteBatchRepository::findAll() {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, product_id, manufacturing_date, expiry_date, purchase_price, selling_price, "
        "physical_quantity, reserved_quantity, blocked_quantity, supplier_id, is_expired, is_blocked "
        "FROM batches ORDER BY expiry_date ASC, id ASC;");
    std::vector<Batch> result;
    while (stmt.step()) result.push_back(mapBatch(stmt));
    return result;
}

std::vector<Batch> SqliteBatchRepository::findByProduct(int productId) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, product_id, manufacturing_date, expiry_date, purchase_price, selling_price, "
        "physical_quantity, reserved_quantity, blocked_quantity, supplier_id, is_expired, is_blocked "
        "FROM batches WHERE product_id = ? ORDER BY expiry_date ASC, id ASC;");
    stmt.bindInt(1, productId);
    std::vector<Batch> result;
    while (stmt.step()) result.push_back(mapBatch(stmt));
    return result;
}

std::vector<Batch> SqliteBatchRepository::findExpired() {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, product_id, manufacturing_date, expiry_date, purchase_price, selling_price, "
        "physical_quantity, reserved_quantity, blocked_quantity, supplier_id, is_expired, is_blocked "
        "FROM batches WHERE is_expired = 1 ORDER BY expiry_date ASC;");
    std::vector<Batch> result;
    while (stmt.step()) result.push_back(mapBatch(stmt));
    return result;
}

std::vector<Batch> SqliteBatchRepository::findBlocked() {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, product_id, manufacturing_date, expiry_date, purchase_price, selling_price, "
        "physical_quantity, reserved_quantity, blocked_quantity, supplier_id, is_expired, is_blocked "
        "FROM batches WHERE is_blocked = 1 ORDER BY id ASC;");
    std::vector<Batch> result;
    while (stmt.step()) result.push_back(mapBatch(stmt));
    return result;
}

std::vector<Batch> SqliteBatchRepository::findLowStock(int threshold) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, product_id, manufacturing_date, expiry_date, purchase_price, selling_price, "
        "physical_quantity, reserved_quantity, blocked_quantity, supplier_id, is_expired, is_blocked "
        "FROM batches WHERE is_expired = 0 AND is_blocked = 0 "
        "AND (physical_quantity - reserved_quantity - blocked_quantity) > 0 "
        "AND (physical_quantity - reserved_quantity - blocked_quantity) <= ? "
        "ORDER BY (physical_quantity - reserved_quantity - blocked_quantity) ASC;");
    stmt.bindInt(1, threshold);
    std::vector<Batch> result;
    while (stmt.step()) result.push_back(mapBatch(stmt));
    return result;
}

int SqliteBatchRepository::create(Batch item) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "INSERT INTO batches(product_id, manufacturing_date, expiry_date, purchase_price, selling_price, "
        "physical_quantity, reserved_quantity, blocked_quantity, supplier_id, is_expired, is_blocked) "
        "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);");
    stmt.bindInt(1, item.productId);
    stmt.bindText(2, item.manufacturingDate);
    stmt.bindText(3, item.expiryDate);
    stmt.bindDouble(4, item.purchasePrice);
    stmt.bindDouble(5, item.sellingPrice);
    stmt.bindInt(6, item.physicalQuantity);
    stmt.bindInt(7, item.reservedQuantity);
    stmt.bindInt(8, item.blockedQuantity);
    stmt.bindInt(9, item.supplierId);
    stmt.bindInt(10, item.isExpired ? 1 : 0);
    stmt.bindInt(11, item.isBlocked ? 1 : 0);
    stmt.exec();
    return db.lastInsertRowId();
}

bool SqliteBatchRepository::updateBatch(int id, const Batch& batch) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "UPDATE batches SET product_id = ?, manufacturing_date = ?, expiry_date = ?, "
        "purchase_price = ?, selling_price = ?, physical_quantity = ?, reserved_quantity = ?, "
        "blocked_quantity = ?, supplier_id = ?, is_expired = ?, is_blocked = ? WHERE id = ?;");
    stmt.bindInt(1, batch.productId);
    stmt.bindText(2, batch.manufacturingDate);
    stmt.bindText(3, batch.expiryDate);
    stmt.bindDouble(4, batch.purchasePrice);
    stmt.bindDouble(5, batch.sellingPrice);
    stmt.bindInt(6, batch.physicalQuantity);
    stmt.bindInt(7, batch.reservedQuantity);
    stmt.bindInt(8, batch.blockedQuantity);
    stmt.bindInt(9, batch.supplierId);
    stmt.bindInt(10, batch.isExpired ? 1 : 0);
    stmt.bindInt(11, batch.isBlocked ? 1 : 0);
    stmt.bindInt(12, id);
    stmt.exec();
    return db.changes() > 0;
}

bool SqliteBatchRepository::reserveStock(int batchId, int quantity) {
    if (quantity <= 0) return false;
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "UPDATE batches SET reserved_quantity = reserved_quantity + ? "
        "WHERE id = ? AND is_expired = 0 AND is_blocked = 0 "
        "AND (physical_quantity - reserved_quantity - blocked_quantity) >= ?;");
    stmt.bindInt(1, quantity);
    stmt.bindInt(2, batchId);
    stmt.bindInt(3, quantity);
    stmt.exec();
    return db.changes() > 0;
}

bool SqliteBatchRepository::releaseStock(int batchId, int quantity) {
    if (quantity <= 0) return false;
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "UPDATE batches SET reserved_quantity = reserved_quantity - ? "
        "WHERE id = ? AND reserved_quantity >= ?;");
    stmt.bindInt(1, quantity);
    stmt.bindInt(2, batchId);
    stmt.bindInt(3, quantity);
    stmt.exec();
    return db.changes() > 0;
}

bool SqliteBatchRepository::deductStock(int batchId, int quantity) {
    if (quantity <= 0) return false;
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "UPDATE batches SET reserved_quantity = reserved_quantity - ?, "
        "physical_quantity = physical_quantity - ? "
        "WHERE id = ? AND reserved_quantity >= ? AND physical_quantity >= ?;");
    stmt.bindInt(1, quantity);
    stmt.bindInt(2, quantity);
    stmt.bindInt(3, batchId);
    stmt.bindInt(4, quantity);
    stmt.bindInt(5, quantity);
    stmt.exec();
    return db.changes() > 0;
}

bool SqliteBatchRepository::restoreSoldStock(int batchId, int quantity) {
    if (quantity <= 0) return false;
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "UPDATE batches SET physical_quantity = physical_quantity + ? WHERE id = ?;");
    stmt.bindInt(1, quantity);
    stmt.bindInt(2, batchId);
    stmt.exec();
    return db.changes() > 0;
}

// ---------------- SqliteOrderRepository ----------------

std::optional<Order> SqliteOrderRepository::findById(int id) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, customer_id, status, total_amount, payment_status, created_at, updated_at, delivery_address "
        "FROM orders WHERE id = ?;");
    stmt.bindInt(1, id);
    if (stmt.step()) return mapOrder(stmt);
    return std::nullopt;
}

std::vector<Order> SqliteOrderRepository::findAll() {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, customer_id, status, total_amount, payment_status, created_at, updated_at, delivery_address "
        "FROM orders ORDER BY id DESC;");
    std::vector<Order> result;
    while (stmt.step()) result.push_back(mapOrder(stmt));
    return result;
}

std::vector<Order> SqliteOrderRepository::findByCustomer(int customerId) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, customer_id, status, total_amount, payment_status, created_at, updated_at, delivery_address "
        "FROM orders WHERE customer_id = ? ORDER BY id DESC;");
    stmt.bindInt(1, customerId);
    std::vector<Order> result;
    while (stmt.step()) result.push_back(mapOrder(stmt));
    return result;
}

std::vector<Order> SqliteOrderRepository::findByStatus(const std::string& status) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, customer_id, status, total_amount, payment_status, created_at, updated_at, delivery_address "
        "FROM orders WHERE status = ? ORDER BY id DESC;");
    stmt.bindText(1, status);
    std::vector<Order> result;
    while (stmt.step()) result.push_back(mapOrder(stmt));
    return result;
}

int SqliteOrderRepository::create(Order item) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "INSERT INTO orders(customer_id, status, total_amount, payment_status, created_at, updated_at, delivery_address) "
        "VALUES(?, ?, ?, ?, ?, ?, ?);");
    stmt.bindInt(1, item.customerId);
    stmt.bindText(2, item.status);
    stmt.bindDouble(3, item.totalAmount);
    stmt.bindText(4, item.paymentStatus);
    stmt.bindText(5, item.createdAt);
    stmt.bindText(6, item.updatedAt);
    stmt.bindText(7, item.deliveryAddress);
    stmt.exec();
    return db.lastInsertRowId();
}

bool SqliteOrderRepository::update(int id, const Order& item) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "UPDATE orders SET status = ?, total_amount = ?, payment_status = ?, updated_at = ?, delivery_address = ? "
        "WHERE id = ?;");
    stmt.bindText(1, item.status);
    stmt.bindDouble(2, item.totalAmount);
    stmt.bindText(3, item.paymentStatus);
    stmt.bindText(4, item.updatedAt);
    stmt.bindText(5, item.deliveryAddress);
    stmt.bindInt(6, id);
    stmt.exec();
    return db.changes() > 0;
}

// ---------------- SqliteOrderItemRepository ----------------

std::vector<OrderItem> SqliteOrderItemRepository::findByOrder(int orderId) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, order_id, product_id, batch_id, quantity, unit_price, total_price "
        "FROM order_items WHERE order_id = ? ORDER BY id ASC;");
    stmt.bindInt(1, orderId);
    std::vector<OrderItem> result;
    while (stmt.step()) result.push_back(mapOrderItem(stmt));
    return result;
}

int SqliteOrderItemRepository::create(OrderItem item) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "INSERT INTO order_items(order_id, product_id, batch_id, quantity, unit_price, total_price) "
        "VALUES(?, ?, ?, ?, ?, ?);");
    stmt.bindInt(1, item.orderId);
    stmt.bindInt(2, item.productId);
    stmt.bindInt(3, item.batchId);
    stmt.bindInt(4, item.quantity);
    stmt.bindDouble(5, item.unitPrice);
    stmt.bindDouble(6, item.totalPrice);
    stmt.exec();
    return db.lastInsertRowId();
}

// ---------------- SqliteAddressRepository ----------------

std::vector<Address> SqliteAddressRepository::findByCustomer(int customerId) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, customer_id, label, street, city, state, postal_code, phone, is_default "
        "FROM addresses WHERE customer_id = ? ORDER BY is_default DESC, id DESC;");
    stmt.bindInt(1, customerId);
    std::vector<Address> result;
    while (stmt.step()) result.push_back(mapAddress(stmt));
    return result;
}

std::optional<Address> SqliteAddressRepository::findById(int id) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, customer_id, label, street, city, state, postal_code, phone, is_default "
        "FROM addresses WHERE id = ?;");
    stmt.bindInt(1, id);
    if (stmt.step()) return mapAddress(stmt);
    return std::nullopt;
}

int SqliteAddressRepository::create(Address addr) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    int createdId = 0;
    db.runInTransaction([&]() {
        if (addr.isDefault) {
            SqliteStmt clearStmt(db.handle(),
                "UPDATE addresses SET is_default = 0 WHERE customer_id = ?;");
            clearStmt.bindInt(1, addr.customerId);
            clearStmt.exec();
        }
        SqliteStmt stmt(db.handle(),
            "INSERT INTO addresses(customer_id, label, street, city, state, postal_code, phone, is_default) "
            "VALUES(?, ?, ?, ?, ?, ?, ?, ?);");
        stmt.bindInt(1, addr.customerId);
        stmt.bindText(2, addr.label);
        stmt.bindText(3, addr.street);
        stmt.bindText(4, addr.city);
        stmt.bindText(5, addr.state);
        stmt.bindText(6, addr.postalCode);
        stmt.bindText(7, addr.phone);
        stmt.bindInt(8, addr.isDefault ? 1 : 0);
        stmt.exec();
        createdId = db.lastInsertRowId();
    });
    return createdId;
}

bool SqliteAddressRepository::setDefault(int customerId, int addressId) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    bool updated = false;
    db.runInTransaction([&]() {
        SqliteStmt clearStmt(db.handle(),
            "UPDATE addresses SET is_default = 0 WHERE customer_id = ?;");
        clearStmt.bindInt(1, customerId);
        clearStmt.exec();

        SqliteStmt setStmt(db.handle(),
            "UPDATE addresses SET is_default = 1 WHERE id = ? AND customer_id = ?;");
        setStmt.bindInt(1, addressId);
        setStmt.bindInt(2, customerId);
        setStmt.exec();
        updated = db.changes() > 0;
    });
    return updated;
}

bool SqliteAddressRepository::remove(int id, int customerId) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(), "DELETE FROM addresses WHERE id = ? AND customer_id = ?;");
    stmt.bindInt(1, id);
    stmt.bindInt(2, customerId);
    stmt.exec();
    return db.changes() > 0;
}

// ---------------- SqliteAuditRepository ----------------

int SqliteAuditRepository::log(const AuditLog& entry) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "INSERT INTO audit_logs(user_id, action, entity_type, entity_id, details, created_at) "
        "VALUES(?, ?, ?, ?, ?, ?);");
    stmt.bindInt(1, entry.userId);
    stmt.bindText(2, entry.action);
    stmt.bindText(3, entry.entityType);
    stmt.bindInt(4, entry.entityId);
    stmt.bindText(5, entry.details);
    stmt.bindText(6, entry.createdAt);
    stmt.exec();
    return db.lastInsertRowId();
}

std::vector<AuditLog> SqliteAuditRepository::findRecent(int limit) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, user_id, action, entity_type, entity_id, details, created_at "
        "FROM audit_logs ORDER BY id DESC LIMIT ?;");
    stmt.bindInt(1, limit);
    std::vector<AuditLog> result;
    while (stmt.step()) {
        AuditLog a;
        a.id = stmt.colInt(0);
        a.userId = stmt.colInt(1);
        a.action = stmt.colText(2);
        a.entityType = stmt.colText(3);
        a.entityId = stmt.colInt(4);
        a.details = stmt.colText(5);
        a.createdAt = stmt.colText(6);
        result.push_back(a);
    }
    return result;
}


// ---------------- SqlitePrescriptionRepository ----------------

std::vector<PrescriptionItem> SqlitePrescriptionRepository::loadItems(int prescriptionId) {
    SqliteStmt stmt(db.handle(),
        "SELECT id, prescription_id, product_id, dose_per_intake, intakes_per_day, max_days "
        "FROM prescription_items WHERE prescription_id = ? ORDER BY id ASC;");
    stmt.bindInt(1, prescriptionId);
    std::vector<PrescriptionItem> items;
    while (stmt.step()) {
        PrescriptionItem it;
        it.id = stmt.colInt(0);
        it.prescriptionId = stmt.colInt(1);
        it.productId = stmt.colInt(2);
        it.dosePerIntake = stmt.colInt(3);
        it.intakesPerDay = stmt.colInt(4);
        it.maxDays = stmt.colInt(5);
        items.push_back(it);
    }
    return items;
}

int SqlitePrescriptionRepository::create(Prescription rx) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    int createdId = 0;
    db.runInTransaction([&]() {
        SqliteStmt stmt(db.handle(),
            "INSERT INTO prescriptions(customer_id, order_id, doctor_name, notes, file_path, "
            "file_name, mime_type, file_data, consent_given, consent_timestamp, status, "
            "reviewer_id, decision_reason, created_at, reviewed_at) "
            "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);");
        stmt.bindInt(1, rx.customerId);
        stmt.bindInt(2, rx.orderId);
        stmt.bindText(3, rx.doctorName);
        stmt.bindText(4, rx.notes);
        stmt.bindText(5, rx.filePath);
        stmt.bindText(6, rx.fileName);
        stmt.bindText(7, rx.mimeType.empty() ? "application/octet-stream" : rx.mimeType);
        stmt.bindText(8, rx.fileData);
        stmt.bindInt(9, rx.consentGiven ? 1 : 0);
        stmt.bindText(10, rx.consentTimestamp);
        stmt.bindText(11, rx.status);
        stmt.bindInt(12, rx.reviewerId);
        stmt.bindText(13, rx.decisionReason);
        stmt.bindText(14, rx.createdAt);
        stmt.bindText(15, rx.reviewedAt);
        stmt.exec();
        createdId = db.lastInsertRowId();

        for (const auto& it : rx.items) {
            SqliteStmt itemStmt(db.handle(),
                "INSERT INTO prescription_items(prescription_id, product_id, dose_per_intake, intakes_per_day, max_days) "
                "VALUES(?, ?, ?, ?, ?);");
            itemStmt.bindInt(1, createdId);
            itemStmt.bindInt(2, it.productId);
            itemStmt.bindInt(3, it.dosePerIntake);
            itemStmt.bindInt(4, it.intakesPerDay);
            itemStmt.bindInt(5, it.maxDays);
            itemStmt.exec();
        }
    });
    return createdId;
}

std::optional<Prescription> SqlitePrescriptionRepository::findById(int id) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, customer_id, order_id, doctor_name, notes, file_path, file_name, mime_type, file_data, "
        "consent_given, consent_timestamp, status, reviewer_id, decision_reason, created_at, reviewed_at "
        "FROM prescriptions WHERE id = ?;");
    stmt.bindInt(1, id);
    if (!stmt.step()) return std::nullopt;
    Prescription rx;
    rx.id = stmt.colInt(0);
    rx.customerId = stmt.colInt(1);
    rx.orderId = stmt.colInt(2);
    rx.doctorName = stmt.colText(3);
    rx.notes = stmt.colText(4);
    rx.filePath = stmt.colText(5);
    rx.fileName = stmt.colText(6);
    rx.mimeType = stmt.colText(7);
    rx.fileData = stmt.colText(8);
    rx.consentGiven = stmt.colInt(9) != 0;
    rx.consentTimestamp = stmt.colText(10);
    rx.status = stmt.colText(11);
    rx.reviewerId = stmt.colInt(12);
    rx.decisionReason = stmt.colText(13);
    rx.createdAt = stmt.colText(14);
    rx.reviewedAt = stmt.colText(15);
    rx.items = loadItems(rx.id);
    return rx;
}

std::vector<Prescription> SqlitePrescriptionRepository::findByCustomer(int customerId) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "SELECT id, customer_id, order_id, doctor_name, notes, file_path, file_name, mime_type, file_data, "
        "consent_given, consent_timestamp, status, reviewer_id, decision_reason, created_at, reviewed_at "
        "FROM prescriptions WHERE customer_id = ? ORDER BY id DESC;");
    stmt.bindInt(1, customerId);
    std::vector<Prescription> result;
    while (stmt.step()) {
        Prescription rx;
        rx.id = stmt.colInt(0);
        rx.customerId = stmt.colInt(1);
        rx.orderId = stmt.colInt(2);
        rx.doctorName = stmt.colText(3);
        rx.notes = stmt.colText(4);
        rx.filePath = stmt.colText(5);
        rx.fileName = stmt.colText(6);
        rx.mimeType = stmt.colText(7);
        rx.fileData = stmt.colText(8);
        rx.consentGiven = stmt.colInt(9) != 0;
        rx.consentTimestamp = stmt.colText(10);
        rx.status = stmt.colText(11);
        rx.reviewerId = stmt.colInt(12);
        rx.decisionReason = stmt.colText(13);
        rx.createdAt = stmt.colText(14);
        rx.reviewedAt = stmt.colText(15);
        result.push_back(std::move(rx));
    }
    for (auto& rx : result) {
        rx.items = loadItems(rx.id);
    }
    return result;
}

std::vector<Prescription> SqlitePrescriptionRepository::findAll(const std::string& statusFilter) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    std::string sql =
        "SELECT id, customer_id, order_id, doctor_name, notes, file_path, file_name, mime_type, file_data, "
        "consent_given, consent_timestamp, status, reviewer_id, decision_reason, created_at, reviewed_at "
        "FROM prescriptions ";
    if (!statusFilter.empty()) {
        sql += "WHERE status = ? ";
    }
    sql += "ORDER BY id DESC;";

    SqliteStmt stmt(db.handle(), sql);
    if (!statusFilter.empty()) {
        stmt.bindText(1, statusFilter);
    }
    std::vector<Prescription> result;
    while (stmt.step()) {
        Prescription rx;
        rx.id = stmt.colInt(0);
        rx.customerId = stmt.colInt(1);
        rx.orderId = stmt.colInt(2);
        rx.doctorName = stmt.colText(3);
        rx.notes = stmt.colText(4);
        rx.filePath = stmt.colText(5);
        rx.fileName = stmt.colText(6);
        rx.mimeType = stmt.colText(7);
        rx.fileData = stmt.colText(8);
        rx.consentGiven = stmt.colInt(9) != 0;
        rx.consentTimestamp = stmt.colText(10);
        rx.status = stmt.colText(11);
        rx.reviewerId = stmt.colInt(12);
        rx.decisionReason = stmt.colText(13);
        rx.createdAt = stmt.colText(14);
        rx.reviewedAt = stmt.colText(15);
        result.push_back(std::move(rx));
    }
    for (auto& rx : result) {
        rx.items = loadItems(rx.id);
    }
    return result;
}

bool SqlitePrescriptionRepository::updateReview(int id, const std::string& status, int reviewerId,
                                                const std::string& reason, const std::string& reviewedAt) {
    std::lock_guard<std::recursive_mutex> lock(db.mutex());
    SqliteStmt stmt(db.handle(),
        "UPDATE prescriptions SET status = ?, reviewer_id = ?, decision_reason = ?, reviewed_at = ? "
        "WHERE id = ?;");
    stmt.bindText(1, status);
    stmt.bindInt(2, reviewerId);
    stmt.bindText(3, reason);
    stmt.bindText(4, reviewedAt);
    stmt.bindInt(5, id);
    stmt.exec();
    return db.changes() > 0;
}
