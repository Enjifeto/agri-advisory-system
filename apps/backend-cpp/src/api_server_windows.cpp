#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <http.h>

#include "agri/diagnosis_engine.hpp"
#include "agri/sqlite_repository.hpp"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace {
using agri::Id;
constexpr const wchar_t* kPrefix = L"http://localhost:8080/";
constexpr int kIterations = 210000;
constexpr std::size_t kBodyLimit = 1024 * 1024;

std::string hex(const unsigned char* bytes, std::size_t size) {
    static constexpr char digits[] = "0123456789abcdef";
    std::string out(size * 2, '0');
    for (std::size_t i = 0; i < size; ++i) {
        out[i * 2] = digits[bytes[i] >> 4];
        out[i * 2 + 1] = digits[bytes[i] & 15];
    }
    return out;
}

std::vector<unsigned char> unhex(const std::string& value) {
    if (value.size() % 2 != 0) throw std::runtime_error("Invalid stored credential.");
    std::vector<unsigned char> out(value.size() / 2);
    auto digit = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (std::size_t i = 0; i < out.size(); ++i) {
        const int hi = digit(value[i * 2]), lo = digit(value[i * 2 + 1]);
        if (hi < 0 || lo < 0) throw std::runtime_error("Invalid stored credential.");
        out[i] = static_cast<unsigned char>((hi << 4) | lo);
    }
    return out;
}

std::pair<std::string, std::string> hash_password(const std::string& password) {
    std::array<unsigned char, 16> salt{};
    std::array<unsigned char, 32> derived{};
    if (RAND_bytes(salt.data(), static_cast<int>(salt.size())) != 1
        || PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()),
            salt.data(), static_cast<int>(salt.size()), kIterations, EVP_sha256(),
            static_cast<int>(derived.size()), derived.data()) != 1)
        throw std::runtime_error("Secure password hashing failed.");
    return {hex(derived.data(), derived.size()), hex(salt.data(), salt.size())};
}

std::string new_token() {
    std::array<unsigned char, 32> bytes{};
    if (RAND_bytes(bytes.data(), static_cast<int>(bytes.size())) != 1)
        throw std::runtime_error("Secure session creation failed.");
    return hex(bytes.data(), bytes.size());
}

std::string sha256_hex(const std::string& value) {
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int length = 0;
    if (EVP_Digest(value.data(), value.size(), digest.data(), &length, EVP_sha256(), nullptr) != 1)
        throw std::runtime_error("Session hashing failed.");
    return hex(digest.data(), length);
}

class Statement {
public:
    Statement(sqlite3* db, const char* sql) : db_(db) {
        if (sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr) != SQLITE_OK) fail();
    }
    ~Statement() { sqlite3_finalize(stmt_); }
    void text(int i, const std::string& v) {
        if (sqlite3_bind_text(stmt_, i, v.data(), static_cast<int>(v.size()), SQLITE_TRANSIENT) != SQLITE_OK) fail();
    }
    void number(int i, Id v) {
        if (sqlite3_bind_int64(stmt_, i, v) != SQLITE_OK) fail();
    }
    bool next() {
        const int rc = sqlite3_step(stmt_);
        if (rc == SQLITE_ROW) return true;
        if (rc == SQLITE_DONE) return false;
        fail();
        return false;
    }
    void done() { if (sqlite3_step(stmt_) != SQLITE_DONE) fail(); }
    std::string value(int i) const {
        const auto* p = sqlite3_column_text(stmt_, i);
        return p ? reinterpret_cast<const char*>(p) : std::string{};
    }
    Id number(int i) const { return sqlite3_column_int64(stmt_, i); }
    sqlite3_stmt* get() const { return stmt_; }
private:
    [[noreturn]] void fail() const { throw std::runtime_error(sqlite3_errmsg(db_)); }
    sqlite3* db_;
    sqlite3_stmt* stmt_ = nullptr;
};

class JsonInput {
public:
    JsonInput(sqlite3* db, std::string body) : db_(db), body_(std::move(body)) {
        Statement s(db_, "SELECT json_valid(?)");
        s.text(1, body_);
        if (!s.next() || s.number(0) != 1) throw std::invalid_argument("Request body must be valid JSON.");
    }
    std::string string(const char* path) const {
        Statement s(db_, "SELECT json_type(?, ?), json_extract(?, ?)");
        s.text(1, body_); s.text(2, path); s.text(3, body_); s.text(4, path);
        if (!s.next() || s.value(0) != "text") throw std::invalid_argument("A required text field is missing or invalid.");
        return s.value(1);
    }
    Id integer(const char* path) const {
        Statement s(db_, "SELECT json_type(?, ?), json_extract(?, ?)");
        s.text(1, body_); s.text(2, path); s.text(3, body_); s.text(4, path);
        if (!s.next() || s.value(0) != "integer") throw std::invalid_argument("A required integer field is missing or invalid.");
        return s.number(1);
    }
    std::vector<Id> integer_array(const char* path) const {
        Statement type(db_, "SELECT json_type(?, ?)");
        type.text(1, body_); type.text(2, path);
        if (!type.next() || type.value(0) != "array") throw std::invalid_argument("A required array field is missing or invalid.");
        Statement items(db_, "SELECT type, value FROM json_each(?, ?)");
        items.text(1, body_); items.text(2, path);
        std::vector<Id> values;
        std::unordered_set<Id> unique;
        while (items.next()) {
            if (items.value(0) != "integer") throw std::invalid_argument("Array values must be integer IDs.");
            const Id id = items.number(1);
            if (id <= 0) throw std::invalid_argument("IDs must be positive.");
            if (unique.insert(id).second) values.push_back(id);
        }
        return values;
    }
private:
    sqlite3* db_;
    std::string body_;
};

std::string quote(sqlite3* db, const std::string& text) {
    Statement s(db, "SELECT json_quote(?)");
    s.text(1, text);
    if (!s.next()) throw std::runtime_error("JSON encoding failed.");
    return s.value(0);
}

std::string symptoms_json(sqlite3* db, const std::unordered_set<Id>& ids) {
    std::vector<Id> sorted(ids.begin(), ids.end());
    std::sort(sorted.begin(), sorted.end());
    std::string out = "[";
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        if (i) out += ',';
        Statement q(db, "SELECT name FROM symptoms WHERE id=?");
        q.number(1, sorted[i]);
        if (!q.next()) throw std::runtime_error("Diagnosis referenced an unknown symptom.");
        out += "{\"id\":" + std::to_string(sorted[i]) + ",\"name\":" + quote(db, q.value(0)) + "}";
    }
    return out + ']';
}

struct User { Id id; std::string role; };

void create_user(sqlite3* db, const std::string& username,
                 const std::string& password, const std::string& role) {
    if (username.size() < 3 || username.size() > 80 || password.size() < 12 || password.size() > 200)
        throw std::invalid_argument("Username must be 3-80 characters and password 12-200 characters.");
    if (role != "FARMER" && role != "EXPERT" && role != "ADMIN")
        throw std::invalid_argument("Role must be FARMER, EXPERT, or ADMIN.");
    const auto credentials = hash_password(password);
    Statement insert(db, "INSERT INTO users(username, password_hash, password_salt, role) VALUES(?, ?, ?, ?)");
    insert.text(1, username); insert.text(2, credentials.first);
    insert.text(3, credentials.second); insert.text(4, role); insert.done();
}

void bootstrap_admin(sqlite3* db) {
    Statement count(db, "SELECT count(*) FROM users WHERE role = 'ADMIN' AND active = 1");
    if (!count.next() || count.number(0) != 0) return;
    const char* username = std::getenv("AGRI_ADMIN_USERNAME");
    const char* password = std::getenv("AGRI_ADMIN_PASSWORD");
    if (!username || !password)
        throw std::runtime_error("First run requires AGRI_ADMIN_USERNAME and AGRI_ADMIN_PASSWORD environment variables.");
    create_user(db, username, password, "ADMIN");
    std::cout << "Initial administrator created from local environment configuration.\n";
}

std::string auth_header(const HTTP_REQUEST& request) {
    const auto& header = request.Headers.KnownHeaders[HttpHeaderAuthorization];
    if (!header.pRawValue) return {};
    const std::string raw(header.pRawValue, header.RawValueLength);
    const std::string prefix = "Bearer ";
    return raw.rfind(prefix, 0) == 0 ? raw.substr(prefix.size()) : std::string{};
}

User authenticate(sqlite3* db, const HTTP_REQUEST& request) {
    const std::string token = auth_header(request);
    if (token.size() != 64) throw std::invalid_argument("Authentication required.");
    Statement query(db, "SELECT u.id, u.role, s.token_hash, s.expires_at, u.active "
                        "FROM sessions s JOIN users u ON u.id = s.user_id WHERE s.token_hash = ?");
    query.text(1, sha256_hex(token));
    if (!query.next() || sqlite3_column_int(query.get(), 4) != 1
        || query.number(3) <= static_cast<Id>(std::time(nullptr)))
        throw std::invalid_argument("Session is invalid or expired. Please sign in again.");
    return {query.number(0), query.value(1)};
}

std::string read_body(HANDLE queue, const HTTP_REQUEST& request) {
    const auto& length_header = request.Headers.KnownHeaders[HttpHeaderContentLength];
    if (!length_header.pRawValue) return {};
    const unsigned long long expected = std::stoull(std::string(length_header.pRawValue, length_header.RawValueLength));
    if (expected > kBodyLimit) throw std::invalid_argument("Request body is too large.");
    std::string body;
    body.reserve(static_cast<std::size_t>(expected));
    std::array<char, 8192> buffer{};
    while (body.size() < expected) {
        ULONG received = 0;
        const ULONG status = HttpReceiveRequestEntityBody(queue, request.RequestId, 0,
            buffer.data(), static_cast<ULONG>(std::min<std::size_t>(buffer.size(), expected - body.size())),
            &received, nullptr);
        if (status != NO_ERROR && status != ERROR_HANDLE_EOF) throw std::runtime_error("Could not receive request body.");
        body.append(buffer.data(), received);
        if (status == ERROR_HANDLE_EOF || received == 0) break;
    }
    if (body.size() != expected) throw std::invalid_argument("Request body was incomplete.");
    return body;
}

std::string utf8_path(const HTTP_REQUEST& request) {
    const auto& url = request.CookedUrl;
    const int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, url.pAbsPath,
        static_cast<int>(url.AbsPathLength / sizeof(wchar_t)), nullptr, 0, nullptr, nullptr);
    if (bytes <= 0) throw std::invalid_argument("Invalid request path.");
    std::string path(static_cast<std::size_t>(bytes), '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, url.pAbsPath,
        static_cast<int>(url.AbsPathLength / sizeof(wchar_t)), path.data(), bytes, nullptr, nullptr);
    return path;
}

struct Response { USHORT status = 200; std::string body; };

std::string diagnosis_json(sqlite3* db, const std::vector<agri::DiagnosisResult>& results) {
    std::string out = "[";
    for (std::size_t i = 0; i < results.size(); ++i) {
        if (i) out += ',';
        const auto& result = results[i];
        out += "{\"problem\":{\"id\":" + std::to_string(result.problem.id)
            + ",\"name\":" + quote(db, result.problem.name)
            + ",\"explanation\":" + quote(db, result.problem.explanation) + "},"
            + "\"score\":{\"matched\":" + std::to_string(result.match.matched_count())
            + ",\"required\":" + std::to_string(result.match.required_count())
            + ",\"percent\":" + std::to_string(result.match.score_percent()) + "},"
            + "\"matched_symptoms\":" + symptoms_json(db, result.match.matched_symptom_ids)
            + ",\"missing_symptoms\":" + symptoms_json(db, result.match.missing_symptom_ids)
            + ",\"advice\":[";
        for (std::size_t j = 0; j < result.problem.advice.size(); ++j) {
            if (j) out += ',';
            const auto& advice = result.problem.advice[j];
            out += "{\"id\":" + std::to_string(advice.id)
                + ",\"treatment\":" + quote(db, advice.treatment)
                + ",\"prevention\":" + quote(db, advice.prevention)
                + ",\"fictional_sample\":" + (advice.fictional_sample ? "true" : "false") + '}';
        }
        out += "]}";
    }
    return out + ']';
}

Response handle(sqlite3* db, agri::SqliteRepository& repository,
                HANDLE queue, const HTTP_REQUEST& request) {
    if (request.Verb == HttpVerbOPTIONS) return {204, ""};
    const std::string path = utf8_path(request);
    const bool post = request.Verb == HttpVerbPOST;
    if (request.Verb == HttpVerbGET && path == "/health") return {200, "{\"status\":\"ok\"}"};
    const std::string body = read_body(queue, request);

    if (request.Verb == HttpVerbGET && path == "/api/crops") {
        Statement q(db, "SELECT json_object('crops', json(COALESCE(json_group_array(json_object('id', id, 'name', name)), '[]'))) FROM crops WHERE active=1");
        return {200, q.next() ? q.value(0) : "{\"crops\":[]}"};
    }
    constexpr const char* symptoms_prefix = "/api/crops/";
    constexpr const char* symptoms_suffix = "/symptoms";
    if (request.Verb == HttpVerbGET && path.rfind(symptoms_prefix, 0) == 0
        && path.size() > std::string(symptoms_prefix).size() + std::string(symptoms_suffix).size()
        && path.compare(path.size() - std::string(symptoms_suffix).size(),
                        std::string(symptoms_suffix).size(), symptoms_suffix) == 0) {
        const auto crop_text = path.substr(std::string(symptoms_prefix).size(),
            path.size() - std::string(symptoms_prefix).size() - std::string(symptoms_suffix).size());
        const Id crop = std::stoll(crop_text);
        Statement q(db, "SELECT json_object('symptoms', json(COALESCE(json_group_array(json_object('id', id, 'name', name)), '[]'))) FROM symptoms WHERE active=1 AND crop_id=?");
        q.number(1, crop);
        return {200, q.next() ? q.value(0) : "{\"symptoms\":[]}"};
    }

    if (post && (path == "/api/auth/register" || path == "/api/auth/login")) {
        JsonInput json(db, body);
        const std::string username = json.string("$.username");
        const std::string password = json.string("$.password");
        Id user_id = 0;
        std::string role;
        if (path == "/api/auth/register") {
            create_user(db, username, password, "FARMER");
            user_id = sqlite3_last_insert_rowid(db);
            role = "FARMER";
        } else {
            Statement q(db, "SELECT id, password_hash, password_salt, role, active FROM users WHERE username=? COLLATE NOCASE");
            q.text(1, username);
            if (!q.next() || sqlite3_column_int(q.get(), 4) != 1) throw std::invalid_argument("Invalid username or password.");
            user_id = q.number(0); role = q.value(3);
            const auto salt = unhex(q.value(2));
            const auto expected = unhex(q.value(1));
            std::vector<unsigned char> actual(expected.size());
            if (PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()),
                salt.data(), static_cast<int>(salt.size()), kIterations, EVP_sha256(),
                static_cast<int>(actual.size()), actual.data()) != 1
                || actual.size() != expected.size()
                || CRYPTO_memcmp(actual.data(), expected.data(), actual.size()) != 0)
                throw std::invalid_argument("Invalid username or password.");
        }
        const std::string token = new_token();
        Statement session(db, "INSERT INTO sessions(user_id, token_hash, expires_at) VALUES(?, ?, ?)");
        session.number(1, user_id); session.text(2, sha256_hex(token));
        session.number(3, static_cast<Id>(std::time(nullptr)) + 12 * 60 * 60); session.done();
        return {200, "{\"token\":" + quote(db, token) + ",\"user\":{\"id\":"
            + std::to_string(user_id) + ",\"role\":" + quote(db, role) + "}}"};
    }

    if (post && path == "/api/auth/logout") {
        const User user = authenticate(db, request);
        const std::string token = auth_header(request);
        Statement remove(db, "DELETE FROM sessions WHERE user_id=? AND token_hash=?");
        remove.number(1, user.id); remove.text(2, sha256_hex(token)); remove.done();
        return {200, "{\"status\":\"signed_out\"}"};
    }

    if (post && path == "/api/analysis") {
        const User user = authenticate(db, request);
        if (user.role != "FARMER") throw std::invalid_argument("Only farmer accounts can run saved analyses.");
        JsonInput json(db, body);
        const Id crop_id = json.integer("$.crop_id");
        const auto symptoms = json.integer_array("$.symptom_ids");
        const auto engine = repository.load_diagnosis_engine();
        const auto results = engine.analyze(crop_id, symptoms);
        const Id analysis_id = repository.save_analysis(user.id, crop_id, symptoms, results);
        return {200, "{\"analysis_id\":" + std::to_string(analysis_id)
            + ",\"results\":" + diagnosis_json(db, results) + "}"};
    }

    if (request.Verb == HttpVerbGET && path == "/api/analysis/history") {
        const User user = authenticate(db, request);
        if (user.role != "FARMER") throw std::invalid_argument("Only farmer accounts can view farmer history.");
        const auto history = repository.history_for_farmer(user.id);
        std::string out = "{\"analyses\":[";
        for (std::size_t i = 0; i < history.size(); ++i) {
            if (i) out += ',';
            const auto& entry = history[i];
            out += "{\"id\":" + std::to_string(entry.id) + ",\"crop_id\":"
                + std::to_string(entry.crop_id) + ",\"created_at\":" + quote(db, entry.created_at)
                + ",\"results\":[";
            for (std::size_t j = 0; j < entry.results.size(); ++j) {
                if (j) out += ',';
                const auto& result = entry.results[j];
                out += "{\"problem\":{\"id\":" + std::to_string(result.problem_id)
                    + ",\"name\":" + quote(db, result.problem_snapshot) + "},\"score\":{\"matched\":"
                    + std::to_string(result.matched_count) + ",\"required\":"
                    + std::to_string(result.required_count) + ",\"percent\":"
                    + std::to_string(result.score_percent) + "},\"matched_symptoms\":"
                    + result.matched_symptoms_json + ",\"missing_symptoms\":"
                    + result.missing_symptoms_json + ",\"advice\":"
                    + result.advice_snapshot_json + "}";
            }
            out += "]}";
        }
        return {200, out + "]}"};
    }

    return {404, "{\"error\":\"Route not found.\"}"};
}

void send_response(HANDLE queue, const HTTP_REQUEST& request, const Response& result) {
    HTTP_RESPONSE response{};
    response.StatusCode = result.status;
    response.pReason = result.status == 204 ? "No Content" : (result.status >= 400 ? "Error" : "OK");
    response.ReasonLength = static_cast<USHORT>(std::strlen(response.pReason));
    response.Headers.KnownHeaders[HttpHeaderContentType].pRawValue = "application/json; charset=utf-8";
    response.Headers.KnownHeaders[HttpHeaderContentType].RawValueLength = 31;
    HTTP_UNKNOWN_HEADER cors[] = {
        {27, 21, "Access-Control-Allow-Origin", "http://localhost:3000"},
        {27, 18, "Access-Control-Allow-Methods", "GET, POST, OPTIONS"},
        {27, 27, "Access-Control-Allow-Headers", "Authorization, Content-Type"},
    };
    response.Headers.pUnknownHeaders = cors;
    response.Headers.UnknownHeaderCount = static_cast<USHORT>(std::size(cors));
    HTTP_DATA_CHUNK chunk{};
    if (!result.body.empty()) {
        chunk.DataChunkType = HttpDataChunkFromMemory;
        chunk.FromMemory.pBuffer = const_cast<char*>(result.body.data());
        chunk.FromMemory.BufferLength = static_cast<ULONG>(result.body.size());
        response.EntityChunkCount = 1;
        response.pEntityChunks = &chunk;
    }
    ULONG sent = 0;
    const ULONG status = HttpSendHttpResponse(queue, request.RequestId,
        HTTP_SEND_RESPONSE_FLAG_DISCONNECT, &response, nullptr, &sent, nullptr, 0, nullptr, nullptr);
    if (status != NO_ERROR) std::cerr << "HTTP response failed: " << status << '\n';
}

void serve(agri::SqliteDatabase& database) {
    HTTPAPI_VERSION version{1, 0};
    ULONG status = HttpInitialize(version, HTTP_INITIALIZE_SERVER, nullptr);
    if (status != NO_ERROR) throw std::runtime_error("HttpInitialize failed: " + std::to_string(status));
    HANDLE queue = nullptr;
    status = HttpCreateHttpHandle(&queue, 0);
    if (status != NO_ERROR) throw std::runtime_error("HttpCreateHttpHandle failed: " + std::to_string(status));
    status = HttpAddUrl(queue, kPrefix, nullptr);
    if (status != NO_ERROR) {
        CloseHandle(queue); HttpTerminate(HTTP_INITIALIZE_SERVER, nullptr);
        throw std::runtime_error("Could not register localhost:8080. Run the documented URL ACL setup. Status=" + std::to_string(status));
    }
    agri::SqliteRepository repository(database);
    std::cout << "Local API listening at http://localhost:8080 (development only).\n";
    std::vector<unsigned char> buffer(64 * 1024);
    while (true) {
        auto* request = reinterpret_cast<HTTP_REQUEST*>(buffer.data());
        ULONG received = 0;
        status = HttpReceiveHttpRequest(queue, HTTP_NULL_ID, 0, request,
            static_cast<ULONG>(buffer.size()), &received, nullptr);
        if (status == ERROR_MORE_DATA) {
            const HTTP_REQUEST_ID request_id = request->RequestId;
            buffer.resize(std::max<std::size_t>(received, buffer.size() * 2));
            request = reinterpret_cast<HTTP_REQUEST*>(buffer.data());
            status = HttpReceiveHttpRequest(queue, request_id, 0, request,
                static_cast<ULONG>(buffer.size()), &received, nullptr);
        }
        if (status != NO_ERROR) { std::cerr << "HTTP receive failed: " << status << '\n'; continue; }
        Response response;
        try { response = handle(database.handle(), repository, queue, *request); }
        catch (const std::invalid_argument& error) { response = {400, "{\"error\":" + quote(database.handle(), error.what()) + "}"}; }
        catch (const std::exception& error) { response = {500, "{\"error\":" + quote(database.handle(), error.what()) + "}"}; }
        send_response(queue, *request, response);
    }
}

}  // namespace

int main() {
    try {
        const char* db_path = std::getenv("AGRI_DB_PATH");
        const std::string path = db_path ? db_path : "data/agri-advisory.sqlite";
        std::filesystem::path parent = std::filesystem::path(path).parent_path();
        if (!parent.empty()) std::filesystem::create_directories(parent);
        agri::SqliteDatabase database(path);
        database.execute_file("database/migrations/001_initial_schema.sql");
        database.execute_file("database/seeds/seed-data.sql");
        bootstrap_admin(database.handle());
        serve(database);
    } catch (const std::exception& error) {
        std::cerr << "API startup failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
