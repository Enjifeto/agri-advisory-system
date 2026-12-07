#pragma once

#include "agri/diagnosis_engine.hpp"
#include "agri/sqlite_database.hpp"

#include <vector>

namespace agri {

class SqliteRepository {
public:
    explicit SqliteRepository(const SqliteDatabase& database) : database_(database) {}
    DiagnosisEngine load_diagnosis_engine() const;
    Id save_analysis(Id farmer_id, Id crop_id,
                     const std::vector<Id>& selected_symptom_ids,
                     const std::vector<DiagnosisResult>& results) const;
    std::vector<Id> history_ids_for_farmer(Id farmer_id) const;

private:
    const SqliteDatabase& database_;
};

}  // namespace agri
