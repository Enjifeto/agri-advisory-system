#pragma once

#include <cstdint>
#include <unordered_set>

namespace agri {

using Id = std::int64_t;

class DiagnosticRule {
public:
    DiagnosticRule(Id id, Id crop_id, Id problem_id,
                   std::unordered_set<Id> required_symptom_ids);

    Id id() const noexcept { return id_; }
    Id crop_id() const noexcept { return crop_id_; }
    Id problem_id() const noexcept { return problem_id_; }
    const std::unordered_set<Id>& required_symptom_ids() const noexcept {
        return required_symptom_ids_;
    }

private:
    Id id_;
    Id crop_id_;
    Id problem_id_;
    std::unordered_set<Id> required_symptom_ids_;
};

}  // namespace agri
