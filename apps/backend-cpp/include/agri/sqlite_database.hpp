#pragma once

#include <sqlite3.h>

#include <string>

namespace agri {

class SqliteDatabase {
public:
    explicit SqliteDatabase(const std::string& path);
    ~SqliteDatabase();

    SqliteDatabase(const SqliteDatabase&) = delete;
    SqliteDatabase& operator=(const SqliteDatabase&) = delete;

    sqlite3* handle() const noexcept { return db_; }
    void execute(const std::string& sql) const;
    void execute_file(const std::string& path) const;

private:
    sqlite3* db_ = nullptr;
};

}  // namespace agri
