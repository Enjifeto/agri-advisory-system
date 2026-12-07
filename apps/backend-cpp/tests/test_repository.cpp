#include "agri/sqlite_repository.hpp"

#include <functional>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
int failures = 0;
void check(bool condition, const char* message) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}
void rejects(const std::function<void()>& action, const char* message) {
    try { action(); check(false, message); }
    catch (const std::invalid_argument&) { check(true, message); }
}
}

int main() {
    using namespace agri;
    std::filesystem::path root = std::filesystem::current_path();
    while (!std::filesystem::exists(root / "database/migrations/001_initial_schema.sql")
           && root.has_parent_path()) root = root.parent_path();
    if (!std::filesystem::exists(root / "database/migrations/001_initial_schema.sql")) {
        std::cerr << "Could not locate repository database migration.\n";
        return 1;
    }
    SqliteDatabase database(":memory:");
    database.execute_file((root / "database/migrations/001_initial_schema.sql").string());
    database.execute_file((root / "database/seeds/seed-data.sql").string());
    database.execute("INSERT INTO users(id, username, password_hash, password_salt, role) "
                     "VALUES(1, 'fictional-farmer', 'test-only-hash', 'test-only-salt', 'FARMER')");
    database.execute("INSERT INTO users(id, username, password_hash, password_salt, role) "
                     "VALUES(2, 'fictional-expert', 'test-only-hash', 'test-only-salt', 'EXPERT')");
    database.execute("UPDATE advice SET treatment = 'Demo \"quoted\" advice\nsecond line' WHERE id = 1501");

    SqliteRepository repository(database);
    const DiagnosisEngine engine = repository.load_diagnosis_engine();
    const auto results = engine.analyze(1, {10, 12, 12});
    check(results.size() == 2, "loads active rules from SQLite");
    check(results.front().problem.advice.size() == 1, "loads linked advice from SQLite");
    check(results.back().problem.advice[0].treatment.find("quoted") != std::string::npos,
          "loads advice text with punctuation");
    const Id analysis_id = repository.save_analysis(1, 1, {10, 12, 12}, results);
    check(analysis_id > 0, "persists analysis with duplicate input deduplicated");
    const auto detailed_history = repository.history_for_farmer(1);
    check(detailed_history.size() == 1, "loads farmer history");
    check(detailed_history[0].results.size() == 2, "loads ranked result snapshots");
    const auto history = repository.history_ids_for_farmer(1);
    check(history.size() == 1 && history.front() == analysis_id, "returns only farmer-owned history IDs");
    rejects([&] { repository.save_analysis(2, 1, {10}, {}); },
            "expert cannot save farmer analysis history");
    rejects([&] { repository.save_analysis(1, 1, {20}, {}); },
            "foreign-crop symptom rejected by persistence layer");
    rejects([&] { repository.history_ids_for_farmer(2); },
            "expert cannot request farmer history");
    rejects([&] { repository.history_for_farmer(2); },
            "expert cannot request detailed farmer history");

    if (failures) {
        std::cerr << failures << " repository test(s) failed.\n";
        return 1;
    }
    std::cout << "Repository tests passed.\n";
    return 0;
}
