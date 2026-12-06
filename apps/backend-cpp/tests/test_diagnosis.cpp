#include "agri/diagnosis_engine.hpp"

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
int failures = 0;

void check(bool condition, const std::string& message) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}

void rejects(const std::function<void()>& action, const std::string& message) {
    try {
        action();
        check(false, message);
    } catch (const std::invalid_argument&) {
        check(true, message);
    }
}

agri::Problem problem(agri::Id id, const std::string& name) {
    return {id, name, "Fictional software demonstration record.",
            {{id + 1000,
              "Demo only: ask a qualified local agricultural expert to confirm before treating.",
              "Demo only: consult locally approved integrated pest management guidance.",
              true}}};
}

agri::DiagnosisEngine fixture() {
    using namespace agri;
    return DiagnosisEngine(
        {{1, "Demo crop A"}, {2, "Demo crop B"}},
        {{10, 1, "Demo symptom A"}, {11, 1, "Demo symptom B"},
         {12, 1, "Demo symptom C"}, {19, 1, "Unmatched demo symptom"},
         {20, 2, "Other crop demo symptom"}},
        {problem(100, "Demo problem A"), problem(101, "Demo problem B"),
         problem(102, "Demo problem C")},
        {{300, 1, 100, {10, 11}}, {100, 1, 101, {10, 11, 12}},
         {200, 1, 102, {10, 11}}});
}

void test_ranking_evidence_and_repeatability() {
    const auto engine = fixture();
    const auto results = engine.analyze(1, {11, 10, 10});
    check(results.size() == 3, "returns all matching rules");
    check(results[0].match.rule->id() == 200, "ties break by ascending rule ID");
    check(results[1].match.rule->id() == 300, "second tied rule order is stable");
    check(results[2].match.rule->id() == 100, "lower match fraction ranks after full matches");
    check(results[0].match.matched_count() == 2, "duplicate selected symptom counts once");
    check(results[2].match.missing_symptom_ids.count(12) == 1, "missing evidence is returned");
    check(results[0].problem.advice.size() == 1, "associated expert advice is returned");
    check(results[0].problem.advice[0].fictional_sample, "sample advice is labeled fictional");
    check(results[0].match.score_percent() == 100, "score percentage is included");
    check(results[2].match.score_percent() == 67, "score percentage rounds for display");

    const auto second = engine.analyze(1, {10, 11, 10});
    check(second.size() == results.size(), "repeat query has same result count");
    for (std::size_t i = 0; i < results.size(); ++i) {
        check(results[i].match.rule->id() == second[i].match.rule->id(),
              "repeat query order is deterministic");
    }
}

void test_input_validation_and_no_match() {
    const auto engine = fixture();
    rejects([&] { engine.analyze(99, {10}); }, "unknown crop rejected");
    rejects([&] { engine.analyze(1, {}); }, "empty symptom selection rejected");
    rejects([&] { engine.analyze(1, {20}); }, "symptom from another crop rejected");
    rejects([&] { engine.analyze(1, {0}); }, "invalid symptom ID rejected");
    rejects([&] { engine.analyze(1, {10}, 0); }, "zero result limit rejected");
    check(engine.analyze(1, {19}).empty(), "valid symptoms with no rule return no-match");
    check(engine.analyze(2, {20}).empty(), "valid other-crop symptom does not cross-match");
}

void test_invalid_knowledge_base() {
    using namespace agri;
    rejects([] {
        std::vector<DiagnosticRule> rules{{1, 1, 1, {1}}, {1, 1, 1, {1}}};
        RuleMatcher matcher(rules);
    }, "duplicate rule IDs rejected");
    rejects([] {
        DiagnosisEngine engine({{1, "Crop"}}, {{2, 99, "Symptom"}}, {}, {});
    }, "symptom with unknown crop rejected");
    rejects([] {
        DiagnosisEngine engine({{1, "Crop"}}, {{2, 1, "Symptom"}},
                               {problem(3, "Problem")}, {{4, 1, 99, {2}}});
    }, "rule with unknown problem rejected");
}

}  // namespace

int main() {
    test_ranking_evidence_and_repeatability();
    test_input_validation_and_no_match();
    test_invalid_knowledge_base();
    if (failures != 0) {
        std::cerr << failures << " diagnosis test(s) failed.\n";
        return 1;
    }
    std::cout << "Diagnosis tests passed.\n";
    return 0;
}
