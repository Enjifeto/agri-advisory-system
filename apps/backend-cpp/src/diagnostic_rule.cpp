#include "agri/diagnostic_rule.hpp"

#include <stdexcept>
#include <utility>

namespace agri {

DiagnosticRule::DiagnosticRule(
    Id id, Id crop_id, Id problem_id,
    std::unordered_set<Id> required_symptom_ids)
    : id_(id), crop_id_(crop_id), problem_id_(problem_id),
      required_symptom_ids_(std::move(required_symptom_ids)) {
    if (id_ <= 0 || crop_id_ <= 0 || problem_id_ <= 0) {
        throw std::invalid_argument("Rule, crop, and problem IDs must be positive.");
    }
    if (required_symptom_ids_.empty()) {
        throw std::invalid_argument("A diagnostic rule needs at least one symptom.");
    }
    for (const Id symptom_id : required_symptom_ids_) {
        if (symptom_id <= 0) {
            throw std::invalid_argument("Symptom IDs must be positive.");
        }
    }
}

}  // namespace agri
