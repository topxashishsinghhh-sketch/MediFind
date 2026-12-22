#include "repositories/sqlite_database.h"

SqliteStmt::SqliteStmt(sqlite3* db, const std::string& sql) {
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::string err = sqlite3_errmsg(db);
        throw std::runtime_error("SQLite prepare failed: " + err);
    }
}

SqliteStmt::~SqliteStmt() {
    if (stmt) sqlite3_finalize(stmt);
}

void SqliteStmt::bindInt(int idx, int val) {
    if (sqlite3_bind_int(stmt, idx, val) != SQLITE_OK) {
        throw std::runtime_error("SQLite bindInt failed");
    }
}

void SqliteStmt::bindDouble(int idx, double val) {
    if (sqlite3_bind_double(stmt, idx, val) != SQLITE_OK) {
        throw std::runtime_error("SQLite bindDouble failed");
    }
}

void SqliteStmt::bindText(int idx, const std::string& val) {
    if (sqlite3_bind_text(stmt, idx, val.c_str(), static_cast<int>(val.size()), SQLITE_TRANSIENT) != SQLITE_OK) {
        throw std::runtime_error("SQLite bindText failed");
    }
}

bool SqliteStmt::step() {
    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) return true;
    if (rc == SQLITE_DONE) return false;
    throw std::runtime_error(std::string("SQLite step failed: ") + sqlite3_errmsg(sqlite3_db_handle(stmt)));
}

void SqliteStmt::exec() {
    int rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE && rc != SQLITE_ROW) {
        throw std::runtime_error(std::string("SQLite exec failed: ") + sqlite3_errmsg(sqlite3_db_handle(stmt)));
    }
}

int SqliteStmt::colInt(int col) const {
    return sqlite3_column_int(stmt, col);
}

double SqliteStmt::colDouble(int col) const {
    return sqlite3_column_double(stmt, col);
}

std::string SqliteStmt::colText(int col) const {
    const unsigned char* txt = sqlite3_column_text(stmt, col);
    return txt ? reinterpret_cast<const char*>(txt) : "";
}

SqliteDatabase::SqliteDatabase(const std::string& dbPath) {
    if (sqlite3_open(dbPath.c_str(), &db) != SQLITE_OK) {
        std::string err = db ? sqlite3_errmsg(db) : "Unknown error";
        if (db) sqlite3_close(db);
        db = nullptr;
        throw std::runtime_error("Failed to open SQLite database: " + err);
    }
    sqlite3_busy_timeout(db, 5000);
    execSql("PRAGMA foreign_keys = ON;");
    execSql("PRAGMA journal_mode = WAL;");
    initSchema();
}

SqliteDatabase::~SqliteDatabase() {
    if (db) sqlite3_close(db);
}

void SqliteDatabase::execSql(const std::string& sql) {
    char* errMsg = nullptr;
    if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK) {
        std::string err = errMsg ? errMsg : "Unknown SQLite error";
        sqlite3_free(errMsg);
        throw std::runtime_error("SQLite exec failed: " + err);
    }
}

void SqliteDatabase::initSchema() {
    execSql(R"SQL(
        CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            email TEXT NOT NULL UNIQUE,
            password_hash TEXT NOT NULL,
            role TEXT NOT NULL CHECK(role IN ('customer', 'employee', 'admin')),
            full_name TEXT NOT NULL,
            phone TEXT NOT NULL DEFAULT '',
            created_at TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS sessions (
            token TEXT PRIMARY KEY,
            user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
            created_at TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS products (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL,
            brand TEXT NOT NULL,
            category TEXT NOT NULL CHECK(category IN ('medicine', 'healthcare')),
            manufacturer TEXT NOT NULL,
            strength TEXT NOT NULL DEFAULT '',
            dosage_form TEXT NOT NULL DEFAULT '',
            prescription_required INTEGER NOT NULL DEFAULT 0,
            description TEXT NOT NULL DEFAULT '',
            image_url TEXT NOT NULL DEFAULT '',
            where_to_use TEXT NOT NULL DEFAULT '',
            how_when_to_use TEXT NOT NULL DEFAULT '',
            safe_age_group TEXT NOT NULL DEFAULT '',
            restricted_age_group TEXT NOT NULL DEFAULT '',
            restriction_level TEXT NOT NULL DEFAULT 'otc',
            suitable_for TEXT NOT NULL DEFAULT '',
            contraindications TEXT NOT NULL DEFAULT '',
            pregnancy_category TEXT NOT NULL DEFAULT '',
            lactation_safety TEXT NOT NULL DEFAULT '',
            renal_impairment TEXT NOT NULL DEFAULT '',
            hepatic_impairment TEXT NOT NULL DEFAULT '',
            drug_interactions TEXT NOT NULL DEFAULT '',
            side_effects TEXT NOT NULL DEFAULT '',
            storage_instructions TEXT NOT NULL DEFAULT '',
            is_archived INTEGER NOT NULL DEFAULT 0,
            created_at TEXT NOT NULL,
            UNIQUE(name, brand)
        );

        CREATE TABLE IF NOT EXISTS batches (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            product_id INTEGER NOT NULL REFERENCES products(id) ON DELETE CASCADE,
            manufacturing_date TEXT NOT NULL,
            expiry_date TEXT NOT NULL,
            purchase_price REAL NOT NULL CHECK(purchase_price >= 0),
            selling_price REAL NOT NULL CHECK(selling_price >= purchase_price),
            physical_quantity INTEGER NOT NULL CHECK(physical_quantity >= 0),
            reserved_quantity INTEGER NOT NULL DEFAULT 0 CHECK(reserved_quantity >= 0),
            blocked_quantity INTEGER NOT NULL DEFAULT 0 CHECK(blocked_quantity >= 0),
            supplier_id INTEGER NOT NULL DEFAULT 0,
            is_expired INTEGER NOT NULL DEFAULT 0,
            is_blocked INTEGER NOT NULL DEFAULT 0,
            CHECK(physical_quantity >= reserved_quantity + blocked_quantity)
        );

        CREATE INDEX IF NOT EXISTS idx_batches_product_expiry ON batches(product_id, expiry_date);

        CREATE TABLE IF NOT EXISTS addresses (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            customer_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
            label TEXT NOT NULL,
            street TEXT NOT NULL,
            city TEXT NOT NULL,
            state TEXT NOT NULL,
            postal_code TEXT NOT NULL,
            phone TEXT NOT NULL DEFAULT '',
            is_default INTEGER NOT NULL DEFAULT 0
        );

        CREATE TABLE IF NOT EXISTS orders (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            customer_id INTEGER NOT NULL REFERENCES users(id),
            status TEXT NOT NULL CHECK(status IN ('pending','payment_failed','paid','processing','packed','dispatched','delivered','cancelled','returned')),
            total_amount REAL NOT NULL CHECK(total_amount >= 0),
            payment_status TEXT NOT NULL CHECK(payment_status IN ('pending','success','failed','refunded')),
            created_at TEXT NOT NULL,
            updated_at TEXT NOT NULL,
            delivery_address TEXT NOT NULL
        );

        CREATE INDEX IF NOT EXISTS idx_orders_customer ON orders(customer_id);

        CREATE TABLE IF NOT EXISTS order_items (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            order_id INTEGER NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
            product_id INTEGER NOT NULL REFERENCES products(id),
            batch_id INTEGER NOT NULL REFERENCES batches(id),
            quantity INTEGER NOT NULL CHECK(quantity > 0),
            unit_price REAL NOT NULL CHECK(unit_price >= 0),
            total_price REAL NOT NULL CHECK(total_price >= 0)
        );

        CREATE INDEX IF NOT EXISTS idx_order_items_order ON order_items(order_id);

        CREATE TABLE IF NOT EXISTS audit_logs (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id INTEGER NOT NULL,
            action TEXT NOT NULL,
            entity_type TEXT NOT NULL,
            entity_id INTEGER NOT NULL DEFAULT 0,
            details TEXT NOT NULL DEFAULT '',
            created_at TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS prescriptions (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            customer_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
            order_id INTEGER NOT NULL DEFAULT 0,
            doctor_name TEXT NOT NULL DEFAULT '',
            notes TEXT NOT NULL DEFAULT '',
            file_path TEXT NOT NULL DEFAULT '',
            file_name TEXT NOT NULL DEFAULT '',
            mime_type TEXT NOT NULL DEFAULT 'application/octet-stream',
            file_data TEXT NOT NULL DEFAULT '',
            consent_given INTEGER NOT NULL CHECK(consent_given IN (0, 1)),
            consent_timestamp TEXT NOT NULL DEFAULT '',
            status TEXT NOT NULL CHECK(status IN ('pending', 'approved', 'rejected')),
            reviewer_id INTEGER NOT NULL DEFAULT 0,
            decision_reason TEXT NOT NULL DEFAULT '',
            created_at TEXT NOT NULL,
            reviewed_at TEXT NOT NULL DEFAULT ''
        );

        CREATE INDEX IF NOT EXISTS idx_prescriptions_customer ON prescriptions(customer_id);

        CREATE TABLE IF NOT EXISTS prescription_items (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            prescription_id INTEGER NOT NULL REFERENCES prescriptions(id) ON DELETE CASCADE,
            product_id INTEGER NOT NULL REFERENCES products(id),
            dose_per_intake INTEGER NOT NULL CHECK(dose_per_intake > 0),
            intakes_per_day INTEGER NOT NULL CHECK(intakes_per_day > 0),
            max_days INTEGER NOT NULL CHECK(max_days > 0),
            UNIQUE(prescription_id, product_id)
        );
    )SQL");
}

int SqliteDatabase::lastInsertRowId() const {
    return static_cast<int>(sqlite3_last_insert_rowid(db));
}

int SqliteDatabase::changes() const {
    return sqlite3_changes(db);
}

void SqliteDatabase::runInTransaction(const std::function<void()>& fn) {
    std::lock_guard<std::recursive_mutex> lock(dbMutex);
    bool isOutermost = (txDepth == 0);
    if (isOutermost) {
        execSql("BEGIN IMMEDIATE;");
    }
    ++txDepth;
    try {
        fn();
        --txDepth;
        if (isOutermost) {
            execSql("COMMIT;");
        }
    } catch (...) {
        --txDepth;
        if (isOutermost) {
            try {
                execSql("ROLLBACK;");
            } catch (...) {
            }
        }
        throw;
    }
}
