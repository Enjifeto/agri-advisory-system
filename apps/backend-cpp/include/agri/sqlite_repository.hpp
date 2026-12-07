#pragma once

#include "agri/diagnosis_engine.hpp"
#include "agri/sqlite_database.hpp"

#include <string>
#include <vector>

namespace agri {

struct AnalysisHistoryResult {
    int rank;
    Id problem_id;
    std::string problem_snapshot;
    std::string matched_symptoms_json;
    std::string missing_symptoms_json;
    std::string advice_snapshot_json;
    int matched_count;
    int required_count;
    int score_percent;
};

struct AnalysisHistory {
    Id id;
    Id crop_id;
    std::string selected_symptoms_json;
    std::string created_at;
    std::vector<AnalysisHistoryResult> results;
};

class SqliteRepository {
public:
    explicit SqliteRepository(const SqliteDatabase& database) : database_(database) {}
    DiagnosisEngine load_diagnosis_engine() const;
    Id save_analysis(Id farmer_id, Id crop_id,
                     const std::vector<Id>& selected_symptom_ids,
                     const std::vector<DiagnosisResult>& results) const;
    std::vector<AnalysisHistory> history_for_farmer(Id farmer_id) const;
    std::vector<Id> history_ids_for_farmer(Id farmer_id) const;

private:
    const SqliteDatabase& database_;
};

}  // namespace agri
