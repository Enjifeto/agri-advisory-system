#pragma once

#include "agri/diagnostic_rule.hpp"

#include <cstddef>
#include <cmath>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace agri {

struct RuleMatch {
    std::shared_ptr<const DiagnosticRule> rule;
    std::unordered_set<Id> matched_symptom_ids;
    std::unordered_set<Id> missing_symptom_ids;

    std::size_t matched_count() const noexcept { return matched_symptom_ids.size(); }
    std::size_t required_count() const noexcept {
        return rule->required_symptom_ids().size();
    }
    double match_rate() const noexcept {
        return static_cast<double>(matched_count()) / required_count();
    }
    int score_percent() const noexcept {
        return static_cast<int>(std::lround(match_rate() * 100.0));
    }
};

class RuleMatcher {
public:
    explicit RuleMatcher(const std::vector<DiagnosticRule>& rules);

    // Returns rules with at least one matching symptom, best first.
    std::vector<RuleMatch> analyze(
        Id crop_id, const std::unordered_set<Id>& selected_symptom_ids,
        std::size_t limit) const;

private:
    // crop ID -> symptom ID -> rules that require that symptom
    std::unordered_map<Id,
        std::unordered_map<Id, std::vector<std::shared_ptr<const DiagnosticRule>>>> index_;
};

}  // namespace agri
