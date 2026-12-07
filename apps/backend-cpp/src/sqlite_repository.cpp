#include "agri/sqlite_repository.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

namespace agri {
namespace {

class Statement {
public:
    Statement(sqlite3* db, const char* sql) : db_(db) {
        if (sqlite3_prepare_v2(db_, sql, -1, &statement_, nullptr) != SQLITE_OK)
            throw std::runtime_error("SQLite prepare failed: " + std::string(sqlite3_errmsg(db_)));
    }
    ~Statement() { sqlite3_finalize(statement_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    sqlite3_stmt* get() const noexcept { return statement_; }
    void bind_id(int index, Id value) {
        if (sqlite3_bind_int64(statement_, index, value) != SQLITE_OK) fail();
    }
    void bind_text(int index, const std::string& value) {
        if (sqlite3_bind_text(statement_, index, value.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK) fail();
    }
    bool next() {
        const int result = sqlite3_step(statement_);
        if (result == SQLITE_ROW) return true;
        if (result == SQLITE_DONE) return false;
        fail();
        return false;
    }
    Id id(int column) const { return sqlite3_column_int64(statement_, column); }
    std::string text(int column) const {
        const auto* value = sqlite3_column_text(statement_, column);
        return value ? reinterpret_cast<const char*>(value) : std::string{};
    }
    void execute() {
        if (sqlite3_step(statement_) != SQLITE_DONE) fail();
    }

private:
    [[noreturn]] void fail() const {
        throw std::runtime_error("SQLite statement failed: " + std::string(sqlite3_errmsg(db_)));
    }
    sqlite3* db_;
    sqlite3_stmt* statement_ = nullptr;
};

std::string id_array_json(const std::unordered_set<Id>& ids) {
    std::vector<Id> ordered(ids.begin(), ids.end());
    std::sort(ordered.begin(), ordered.end());
    std::string result = "[";
    for (std::size_t i = 0; i < ordered.size(); ++i) {
        if (i) result += ',';
        result += std::to_string(ordered[i]);
    }
    return result + ']';
}

std::string json_string(const std::string& value) {
    std::string result = "\"";
    for (const unsigned char c : value) {
        switch (c) {
            case '"': result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\b': result += "\\b"; break;
            case '\f': result += "\\f"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default:
                if (c < 0x20) {
                    static constexpr char hex[] = "0123456789abcdef";
                    result += "\\u00";
                    result += hex[c >> 4];
                    result += hex[c & 0x0f];
                } else result += static_cast<char>(c);
        }
    }
    return result + '"';
}

std::string advice_json(const std::vector<Advice>& advice) {
    std::string result = "[";
    for (std::size_t i = 0; i < advice.size(); ++i) {
        if (i) result += ',';
        result += "{\"id\":" + std::to_string(advice[i].id)
            + ",\"treatment\":" + json_string(advice[i].treatment)
            + ",\"prevention\":" + json_string(advice[i].prevention)
            + ",\"fictional_sample\":" + (advice[i].fictional_sample ? "true" : "false") + '}';
    }
    return result + ']';
}

}  // namespace

DiagnosisEngine SqliteRepository::load_diagnosis_engine() const {
    std::vector<Crop> crops;
    std::vector<Symptom> symptoms;
    std::vector<Problem> problems;
    std::vector<DiagnosticRule> rules;
    auto* db = database_.handle();

    {
        Statement query(db, "SELECT id, name FROM crops WHERE active = 1 ORDER BY id");
        while (query.next()) crops.push_back({query.id(0), query.text(1)});
    }
    {
        Statement query(db, "SELECT id, crop_id, name FROM symptoms WHERE active = 1 ORDER BY id");
        while (query.next()) symptoms.push_back({query.id(0), query.id(1), query.text(2)});
    }
    {
        Statement query(db, "SELECT id, name, explanation FROM problems WHERE active = 1 ORDER BY id");
        while (query.next()) problems.push_back({query.id(0), query.text(1), query.text(2), {}});
    }
    std::unordered_map<Id, std::size_t> problem_positions;
    for (std::size_t i = 0; i < problems.size(); ++i) problem_positions.emplace(problems[i].id, i);
    {
        Statement query(db, "SELECT id, problem_id, treatment, prevention, is_fictional "
                            "FROM advice WHERE active = 1 ORDER BY id");
        while (query.next()) {
            const auto problem = problem_positions.find(query.id(1));
            if (problem != problem_positions.end()) {
                problems[problem->second].advice.push_back(
                    {query.id(0), query.text(2), query.text(3), sqlite3_column_int(query.get(), 4) != 0});
            }
        }
    }

    std::unordered_map<Id, std::unordered_set<Id>> symptoms_by_rule;
    {
        Statement query(db, "SELECT rs.rule_id, rs.symptom_id FROM rule_symptoms rs "
                            "JOIN diagnostic_rules r ON r.id = rs.rule_id "
                            "WHERE r.active = 1 ORDER BY rs.rule_id, rs.symptom_id");
        while (query.next()) symptoms_by_rule[query.id(0)].insert(query.id(1));
    }
    {
        Statement query(db, "SELECT id, crop_id, problem_id FROM diagnostic_rules "
                            "WHERE active = 1 ORDER BY id");
        while (query.next()) {
            rules.emplace_back(query.id(0), query.id(1), query.id(2),
                               symptoms_by_rule[query.id(0)]);
        }
    }
    return DiagnosisEngine(std::move(crops), std::move(symptoms),
                           std::move(problems), std::move(rules));
}

Id SqliteRepository::save_analysis(Id farmer_id, Id crop_id,
                                   const std::vector<Id>& selected_symptom_ids,
                                   const std::vector<DiagnosisResult>& results) const {
    if (farmer_id <= 0 || crop_id <= 0 || selected_symptom_ids.empty())
        throw std::invalid_argument("A farmer, crop, and at least one symptom are required.");
    auto* db = database_.handle();
    Statement user(db, "SELECT role, active FROM users WHERE id = ?");
    user.bind_id(1, farmer_id);
    if (!user.next() || user.text(0) != "FARMER" || sqlite3_column_int(user.get(), 1) != 1)
        throw std::invalid_argument("Only an active farmer account can save this analysis.");

    std::unordered_set<Id> selected(selected_symptom_ids.begin(), selected_symptom_ids.end());
    std::string selected_json = "[";
    std::vector<Id> ordered(selected.begin(), selected.end());
    std::sort(ordered.begin(), ordered.end());
    for (std::size_t i = 0; i < ordered.size(); ++i) {
        if (ordered[i] <= 0) throw std::invalid_argument("Symptom IDs must be positive.");
        Statement valid_symptom(db, "SELECT 1 FROM symptoms WHERE id = ? AND crop_id = ? AND active = 1");
        valid_symptom.bind_id(1, ordered[i]);
        valid_symptom.bind_id(2, crop_id);
        if (!valid_symptom.next()) throw std::invalid_argument("Selected symptom does not belong to the crop.");
        if (i) selected_json += ',';
        selected_json += std::to_string(ordered[i]);
    }
    selected_json += ']';

    database_.execute("BEGIN IMMEDIATE");
    try {
        Statement insert(db, "INSERT INTO analyses(farmer_id, crop_id, selected_symptoms_json) VALUES(?, ?, ?)");
        insert.bind_id(1, farmer_id);
        insert.bind_id(2, crop_id);
        insert.bind_text(3, selected_json);
        insert.execute();
        const Id analysis_id = sqlite3_last_insert_rowid(db);

        for (std::size_t i = 0; i < results.size(); ++i) {
            const auto& result = results[i];
            const std::string problem_snapshot = result.problem.name + ": " + result.problem.explanation;
            Statement row(db, "INSERT INTO analysis_results(analysis_id, rank, rule_id, problem_id, "
                "matched_symptoms_json, missing_symptoms_json, matched_count, required_count, "
                "score_percent, problem_snapshot, advice_snapshot_json) "
                "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
            row.bind_id(1, analysis_id);
            row.bind_id(2, static_cast<Id>(i + 1));
            row.bind_id(3, result.match.rule->id());
            row.bind_id(4, result.problem.id);
            row.bind_text(5, id_array_json(result.match.matched_symptom_ids));
            row.bind_text(6, id_array_json(result.match.missing_symptom_ids));
            row.bind_id(7, static_cast<Id>(result.match.matched_count()));
            row.bind_id(8, static_cast<Id>(result.match.required_count()));
            row.bind_id(9, result.match.score_percent());
            row.bind_text(10, problem_snapshot);
            row.bind_text(11, advice_json(result.problem.advice));
            row.execute();
        }
        database_.execute("COMMIT");
        return analysis_id;
    } catch (...) {
        try { database_.execute("ROLLBACK"); } catch (...) {}
        throw;
    }
}

std::vector<Id> SqliteRepository::history_ids_for_farmer(Id farmer_id) const {
    if (farmer_id <= 0) throw std::invalid_argument("Farmer ID must be positive.");
    Statement owner(database_.handle(), "SELECT role, active FROM users WHERE id = ?");
    owner.bind_id(1, farmer_id);
    if (!owner.next() || owner.text(0) != "FARMER" || sqlite3_column_int(owner.get(), 1) != 1)
        throw std::invalid_argument("Analysis history is available only to the active farmer account.");
    Statement query(database_.handle(),
        "SELECT id FROM analyses WHERE farmer_id = ? ORDER BY created_at DESC, id DESC");
    query.bind_id(1, farmer_id);
    std::vector<Id> ids;
    while (query.next()) ids.push_back(query.id(0));
    return ids;
}

std::vector<AnalysisHistory> SqliteRepository::history_for_farmer(Id farmer_id) const {
    if (farmer_id <= 0) throw std::invalid_argument("Farmer ID must be positive.");
    Statement owner(database_.handle(), "SELECT role, active FROM users WHERE id = ?");
    owner.bind_id(1, farmer_id);
    if (!owner.next() || owner.text(0) != "FARMER" || sqlite3_column_int(owner.get(), 1) != 1)
        throw std::invalid_argument("Analysis history is available only to the active farmer account.");

    Statement query(database_.handle(),
        "SELECT a.id, a.crop_id, a.selected_symptoms_json, a.created_at, "
        "r.rank, r.problem_id, r.problem_snapshot, r.matched_symptoms_json, "
        "r.missing_symptoms_json, r.advice_snapshot_json, r.matched_count, "
        "r.required_count, r.score_percent "
        "FROM analyses a LEFT JOIN analysis_results r ON r.analysis_id = a.id "
        "WHERE a.farmer_id = ? ORDER BY a.created_at DESC, a.id DESC, r.rank ASC");
    query.bind_id(1, farmer_id);
    std::vector<AnalysisHistory> history;
    while (query.next()) {
        const Id analysis_id = query.id(0);
        if (history.empty() || history.back().id != analysis_id)
            history.push_back({analysis_id, query.id(1), query.text(2), query.text(3), {}});
        if (sqlite3_column_type(query.get(), 4) != SQLITE_NULL) {
            history.back().results.push_back({
                static_cast<int>(sqlite3_column_int(query.get(), 4)), query.id(5),
                query.text(6), query.text(7), query.text(8), query.text(9),
                sqlite3_column_int(query.get(), 10), sqlite3_column_int(query.get(), 11),
                sqlite3_column_int(query.get(), 12)});
        }
    }
    return history;
}

}  // namespace agri
