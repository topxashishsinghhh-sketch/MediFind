#pragma once
#include "repositories/repository_interfaces.h"
#include "sqlite3.h"
#include <functional>
#include <mutex>
#include <stdexcept>
#include <string>

class SqliteStmt {
private:
    sqlite3_stmt* stmt = nullptr;

public:
    SqliteStmt(sqlite3* db, const std::string& sql);
    ~SqliteStmt();

    SqliteStmt(const SqliteStmt&) = delete;
    SqliteStmt& operator=(const SqliteStmt&) = delete;

    void bindInt(int idx, int val);
    void bindDouble(int idx, double val);
    void bindText(int idx, const std::string& val);

    bool step();
    void exec();

    int colInt(int col) const;
    double colDouble(int col) const;
    std::string colText(int col) const;
};

class SqliteDatabase : public ITransactionManager {
private:
    sqlite3* db = nullptr;
    mutable std::recursive_mutex dbMutex;
    int txDepth = 0;

    void execSql(const std::string& sql);
    void initSchema();

public:
    explicit SqliteDatabase(const std::string& dbPath);
    ~SqliteDatabase() override;

    SqliteDatabase(const SqliteDatabase&) = delete;
    SqliteDatabase& operator=(const SqliteDatabase&) = delete;

    sqlite3* handle() const { return db; }
    std::recursive_mutex& mutex() const { return dbMutex; }
    int lastInsertRowId() const;
    int changes() const;

    void runInTransaction(const std::function<void()>& fn) override;
};
