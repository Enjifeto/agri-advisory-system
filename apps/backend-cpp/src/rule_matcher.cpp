#include "agri/rule_matcher.hpp"

#include <algorithm>
#include <queue>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace agri {
namespace {

int compare_fractions(std::size_t left_numerator, std::size_t left_denominator,
                      std::size_t right_numerator, std::size_t right_denominator) {
    bool reversed = false;
    while (true) {
        const std::size_t left_whole = left_numerator / left_denominator;
        const std::size_t right_whole = right_numerator / right_denominator;
        if (left_whole != right_whole) {
            const int comparison = left_whole < right_whole ? -1 : 1;
            return reversed ? -comparison : comparison;
        }
        const std::size_t left_remainder = left_numerator % left_denominator;
        const std::size_t right_remainder = right_numerator % right_denominator;
        if (left_remainder == 0 || right_remainder == 0) {
            const int comparison = left_remainder == right_remainder ? 0
                : (left_remainder == 0 ? -1 : 1);
            return reversed ? -comparison : comparison;
        }
        left_numerator = left_denominator;
        left_denominator = left_remainder;
        right_numerator = right_denominator;
        right_denominator = right_remainder;
        reversed = !reversed;
    }
}

bool better(const RuleMatch& left, const RuleMatch& right) {
    const int score_order = compare_fractions(
        left.matched_count(), left.required_count(),
        right.matched_count(), right.required_count());
    if (score_order != 0) {
        return score_order > 0;
    }
    if (left.matched_count() != right.matched_count()) {
        return left.matched_count() > right.matched_count();
    }
    return left.rule->id() < right.rule->id();
}

}  // namespace

RuleMatcher::RuleMatcher(const std::vector<DiagnosticRule>& rules) {
    std::unordered_set<Id> seen_rule_ids;
    for (const DiagnosticRule& rule : rules) {
        if (!seen_rule_ids.insert(rule.id()).second) {
            throw std::invalid_argument("Diagnostic rule IDs must be unique.");
        }
        auto shared_rule = std::make_shared<const DiagnosticRule>(rule);
        auto& by_symptom = index_[rule.crop_id()];
        for (const Id symptom_id : rule.required_symptom_ids()) {
            by_symptom[symptom_id].push_back(shared_rule);
        }
    }
}

std::vector<RuleMatch> RuleMatcher::analyze(
    Id crop_id, const std::unordered_set<Id>& selected_symptom_ids,
    std::size_t limit) const {
    if (crop_id <= 0) {
        throw std::invalid_argument("Crop ID must be positive.");
    }
    if (limit == 0) {
        throw std::invalid_argument("Result limit must be positive.");
    }
    for (const Id symptom_id : selected_symptom_ids) {
        if (symptom_id <= 0) {
            throw std::invalid_argument("Symptom IDs must be positive.");
        }
    }
    if (selected_symptom_ids.empty()) {
        return {};
    }

    const auto crop = index_.find(crop_id);
    if (crop == index_.end()) {
        return {};
    }

    std::unordered_map<Id, RuleMatch> candidates;
    for (const Id symptom_id : selected_symptom_ids) {
        const auto posting = crop->second.find(symptom_id);
        if (posting == crop->second.end()) {
            continue;
        }
        for (const auto& rule : posting->second) {
            auto inserted = candidates.try_emplace(
                rule->id(), RuleMatch{rule, {}, {}});
            inserted.first->second.matched_symptom_ids.insert(symptom_id);
        }
    }

    // The comparator makes the priority-queue top the worst retained match.
    auto worse_first = [](const RuleMatch& left, const RuleMatch& right) {
        return better(left, right);
    };
    std::priority_queue<RuleMatch, std::vector<RuleMatch>, decltype(worse_first)>
        best(worse_first);

    for (auto& entry : candidates) {
        RuleMatch match = std::move(entry.second);
        match.missing_symptom_ids = match.rule->required_symptom_ids();
        for (const Id matched_id : match.matched_symptom_ids) {
            match.missing_symptom_ids.erase(matched_id);
        }

        if (best.size() < limit) {
            best.push(std::move(match));
        } else if (better(match, best.top())) {
            best.pop();
            best.push(std::move(match));
        }
    }

    std::vector<RuleMatch> results;
    results.reserve(best.size());
    while (!best.empty()) {
        results.push_back(best.top());
        best.pop();
    }
    std::sort(results.begin(), results.end(), better);
    return results;
}

}  // namespace agri
