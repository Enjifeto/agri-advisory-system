#include "agri/sqlite_database.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace agri {

SqliteDatabase::SqliteDatabase(const std::string& path) {
    const int result = sqlite3_open_v2(path.c_str(), &db_,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, nullptr);
    if (result != SQLITE_OK) {
        const std::string message = db_ ? sqlite3_errmsg(db_) : "could not allocate SQLite handle";
        if (db_) sqlite3_close(db_);
        db_ = nullptr;
        throw std::runtime_error("Could not open SQLite database: " + message);
    }
    sqlite3_busy_timeout(db_, 5000);
    execute("PRAGMA foreign_keys = ON;");
}

SqliteDatabase::~SqliteDatabase() {
    if (db_) sqlite3_close(db_);
}

void SqliteDatabase::execute(const std::string& sql) const {
    char* error = nullptr;
    const int result = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &error);
    if (result != SQLITE_OK) {
        const std::string message = error ? error : sqlite3_errmsg(db_);
        sqlite3_free(error);
        throw std::runtime_error("SQLite error: " + message);
    }
}

void SqliteDatabase::execute_file(const std::string& path) const {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Could not open SQL file: " + path);
    std::ostringstream contents;
    contents << input.rdbuf();
    if (!input.good() && !input.eof()) throw std::runtime_error("Could not read SQL file: " + path);
    execute(contents.str());
}

}  // namespace agri
