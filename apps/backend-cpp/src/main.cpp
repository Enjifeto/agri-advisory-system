#include "agri/diagnosis_engine.hpp"

#include <algorithm>
#include <iostream>
#include <unordered_set>
#include <vector>

namespace {
void print_ids(const std::unordered_set<agri::Id>& ids) {
    std::vector<agri::Id> ordered(ids.begin(), ids.end());
    std::sort(ordered.begin(), ordered.end());
    for (const agri::Id id : ordered) std::cout << ' ' << id;
}
}  // namespace

int main() {
    using namespace agri;
    const std::vector<Crop> crops{{1, "Demo crop A"}};
    const std::vector<Symptom> symptoms{
        {10, 1, "Demo leaf spots"}, {11, 1, "Demo yellowing"},
        {12, 1, "Demo curling"}};
    const std::vector<Problem> problems{
        {501, "Fictional sample problem A",
         "Fictional record for software demonstration only.",
         {{1501,
           "Demo only: ask a qualified local agricultural expert to confirm before treating.",
           "Demo only: consult locally approved integrated pest management guidance.",
           true}}},
        {502, "Fictional sample problem B",
         "Fictional record for software demonstration only.",
         {{1502,
           "Demo only: ask a qualified local agricultural expert to confirm before treating.",
           "Demo only: consult locally approved integrated pest management guidance.",
           true}}}};
    const std::vector<DiagnosticRule> rules{
        {101, 1, 501, {10, 11, 12}},
        {102, 1, 502, {10, 12}},
    };

    const DiagnosisEngine engine(crops, symptoms, problems, rules);
    const auto results = engine.analyze(1, {10, 12, 12});
    if (results.empty()) {
        std::cout << "No matching rule. Please consult an agricultural expert.\n";
        return 0;
    }
    for (const DiagnosisResult& result : results) {
        std::cout << result.problem.name << " - match "
                  << result.match.matched_count() << '/'
                  << result.match.required_count() << " ("
                  << result.match.score_percent() << "%)\n";
        std::cout << "Matched symptom IDs:";
        print_ids(result.match.matched_symptom_ids);
        std::cout << "\nMissing symptom IDs:";
        print_ids(result.match.missing_symptom_ids);
        std::cout << '\n';
        for (const Advice& advice : result.problem.advice) {
            std::cout << "Treatment: " << advice.treatment << '\n'
                      << "Prevention: " << advice.prevention << '\n';
        }
    }
    std::cout << "These are fictional software examples, not agricultural guidance.\n";
    return 0;
}
