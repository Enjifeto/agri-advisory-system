#include "agri/diagnosis_engine.hpp"

#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace agri {
namespace {
void require_positive_id(Id id, const char* label) {
    if (id <= 0) throw std::invalid_argument(std::string(label) + " ID must be positive.");
}
void require_text(const std::string& text, const char* label) {
    if (text.empty()) throw std::invalid_argument(std::string(label) + " must not be empty.");
}
}  // namespace

DiagnosisEngine::DiagnosisEngine(std::vector<Crop> crops,
                                 std::vector<Symptom> symptoms,
                                 std::vector<Problem> problems,
                                 std::vector<DiagnosticRule> rules)
    : crops_(std::move(crops)), matcher_(rules) {
    std::unordered_set<Id> crop_ids;
    for (const Crop& crop : crops_) {
        require_positive_id(crop.id, "Crop");
        require_text(crop.name, "Crop name");
        if (!crop_ids.insert(crop.id).second) throw std::invalid_argument("Crop IDs must be unique.");
    }

    std::unordered_set<Id> symptom_ids;
    for (Symptom& symptom : symptoms) {
        require_positive_id(symptom.id, "Symptom");
        require_positive_id(symptom.crop_id, "Symptom crop");
        require_text(symptom.name, "Symptom name");
        if (!crop_ids.count(symptom.crop_id)) throw std::invalid_argument("A symptom references an unknown crop.");
        if (!symptom_ids.insert(symptom.id).second) throw std::invalid_argument("Symptom IDs must be unique.");
        symptoms_by_crop_[symptom.crop_id].push_back(std::move(symptom));
    }

    std::unordered_set<Id> advice_ids;
    for (Problem& problem : problems) {
        require_positive_id(problem.id, "Problem");
        require_text(problem.name, "Problem name");
        require_text(problem.explanation, "Problem explanation");
        for (const Advice& advice : problem.advice) {
            require_positive_id(advice.id, "Advice");
            require_text(advice.treatment, "Treatment advice");
            require_text(advice.prevention, "Prevention advice");
            if (!advice_ids.insert(advice.id).second) throw std::invalid_argument("Advice IDs must be unique.");
        }
        if (!problems_by_id_.emplace(problem.id, std::move(problem)).second)
            throw std::invalid_argument("Problem IDs must be unique.");
    }

    std::unordered_set<Id> rule_ids;
    for (const DiagnosticRule& rule : rules) {
        if (!rule_ids.insert(rule.id()).second) throw std::invalid_argument("Diagnostic rule IDs must be unique.");
        if (!crop_ids.count(rule.crop_id())) throw std::invalid_argument("A rule references an unknown crop.");
        const auto problem = problems_by_id_.find(rule.problem_id());
        if (problem == problems_by_id_.end()) throw std::invalid_argument("A rule references an unknown problem.");
        if (problem->second.advice.empty()) throw std::invalid_argument("A problem needs advice before use in a rule.");
        const auto crop_symptoms = symptoms_by_crop_.find(rule.crop_id());
        for (const Id symptom_id : rule.required_symptom_ids()) {
            if (crop_symptoms == symptoms_by_crop_.end()) throw std::invalid_argument("A rule references a symptom outside its crop.");
            const auto found = std::find_if(crop_symptoms->second.begin(), crop_symptoms->second.end(),
                [symptom_id](const Symptom& symptom) { return symptom.id == symptom_id; });
            if (found == crop_symptoms->second.end()) throw std::invalid_argument("A rule references a symptom outside its crop.");
        }
    }
}

const std::vector<Symptom>& DiagnosisEngine::symptoms_for(Id crop_id) const {
    const auto crop = std::find_if(crops_.begin(), crops_.end(),
        [crop_id](const Crop& item) { return item.id == crop_id; });
    if (crop == crops_.end()) throw std::invalid_argument("Unknown crop ID.");
    static const std::vector<Symptom> no_symptoms;
    const auto found = symptoms_by_crop_.find(crop_id);
    return found == symptoms_by_crop_.end() ? no_symptoms : found->second;
}

std::vector<DiagnosisResult> DiagnosisEngine::analyze(
    Id crop_id, const std::vector<Id>& selected_symptom_ids, std::size_t limit) const {
    const auto& crop_symptoms = symptoms_for(crop_id);
    if (selected_symptom_ids.empty()) throw std::invalid_argument("Select at least one symptom.");
    if (limit == 0) throw std::invalid_argument("Result limit must be positive.");

    std::unordered_set<Id> valid_ids;
    for (const Symptom& symptom : crop_symptoms) valid_ids.insert(symptom.id);
    std::unordered_set<Id> unique_ids;
    for (const Id symptom_id : selected_symptom_ids) {
        if (!valid_ids.count(symptom_id)) throw std::invalid_argument("Unknown symptom ID for selected crop.");
        unique_ids.insert(symptom_id);
    }

    const auto matches = matcher_.analyze(crop_id, unique_ids, limit);
    std::vector<DiagnosisResult> results;
    results.reserve(matches.size());
    for (const RuleMatch& match : matches)
        results.push_back({match, problems_by_id_.at(match.rule->problem_id())});
    return results;
}

}  // namespace agri
