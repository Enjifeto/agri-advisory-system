#pragma once

#include "agri/rule_matcher.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace agri {

struct Crop {
    Id id;
    std::string name;
};

struct Symptom {
    Id id;
    Id crop_id;
    std::string name;
};

struct Advice {
    Id id;
    std::string treatment;
    std::string prevention;
    bool fictional_sample = false;
};

struct Problem {
    Id id;
    std::string name;
    std::string explanation;
    std::vector<Advice> advice;
};

struct DiagnosisResult {
    RuleMatch match;
    Problem problem;
};

/** Validates knowledge-base relationships and provides safe analysis inputs. */
class DiagnosisEngine {
public:
    DiagnosisEngine(std::vector<Crop> crops, std::vector<Symptom> symptoms,
                    std::vector<Problem> problems,
                    std::vector<DiagnosticRule> rules);

    const std::vector<Crop>& crops() const noexcept { return crops_; }
    const std::vector<Symptom>& symptoms_for(Id crop_id) const;

    // Duplicate symptom IDs are deduplicated. Unknown IDs and empty selection
    // are validation errors. A valid selection with no rule match returns {}.
    std::vector<DiagnosisResult> analyze(
        Id crop_id, const std::vector<Id>& selected_symptom_ids,
        std::size_t limit = 5) const;

private:
    std::vector<Crop> crops_;
    std::unordered_map<Id, std::vector<Symptom>> symptoms_by_crop_;
    std::unordered_map<Id, Problem> problems_by_id_;
    RuleMatcher matcher_;
};

}  // namespace agri
