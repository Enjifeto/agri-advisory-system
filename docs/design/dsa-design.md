# Data Structures and Algorithms in the Advisory System

## Core problem

Find rules for the selected crop that overlap the farmer's symptoms, rank them by symptom match level, and return a limited number of explainable results. The C++17 implementation is in `apps/backend-cpp/`.

## Object-oriented model

- `DiagnosticRule` encapsulates validated rule, crop, problem, and required symptom IDs. Its state is private and exposed through read-only accessors.
- `RuleMatch` carries a rule and the matched/missing symptom evidence used by the UI.
- `RuleMatcher` owns an index built from rules and provides the `analyze` operation. It does not own web or database concerns.

The example rule `{10, 11, 12}` matched with selected symptoms `{10, 12, 99}` yields matched `{10, 12}`, missing `{11}`, and match level `2/3`. This follows requirement BR-05: selected required symptoms divided by all symptoms required by the rule. Rules with zero overlap are excluded. Ties are ordered by matched symptom count, then ascending rule ID. Fractions are compared exactly with a continued-fraction comparator; displayed percentages are rounded.

## Data structures

| Structure | Use | Reason |
|---|---|---|
| `std::unordered_set<Id>` | Required and selected symptom IDs | Deduplicates IDs and offers expected constant-time lookup. |
| Nested `std::unordered_map` | `crop -> symptom -> rules` | Inverted index jumps directly to rules that may match the selected crop and symptom. |
| `std::unordered_map<Id, RuleMatch>` | Candidate rule ID to accumulated evidence | Aggregates each matching symptom under one candidate rule. |
| `std::priority_queue` | Keeps the best `k` candidates | Avoids sorting all candidates when only a few results are requested. |
| `std::vector` | Final results | Holds the bounded result set and sorts it for deterministic presentation. |

## Algorithm

1. Build an inverted index once from active rules. For each required symptom, add the rule to its crop/symptom posting list.
2. For an analysis, inspect posting lists for the selected crop and each selected symptom.
3. Aggregate candidate rules and matched symptom IDs.
4. Calculate missing symptoms and match rate for each candidate.
5. Keep the best `k` results in a heap whose top is the worst currently retained result; replace that result when a better candidate is found. Exact fraction comparison avoids floating-point tie drift and cross-product overflow.
6. Sort the at-most-`k` results by match rate descending, matched count descending, and rule ID ascending.

## Complexity

Let `T` be the total number of rule-symptom links, `U` selected symptoms, `L` posting-list links visited, `C` distinct candidates, `M` total required symptoms examined across candidates, and `k` the result limit.

- Index build: expected `O(T)` time and `O(T)` space.
- Query: expected `O(U + L + M + (C log k + k log k) log R)` time and `O(C + k + M)` temporary/result space.
- Hash operations are expected `O(1)`; adversarial collisions can worsen the bounds.

The index avoids scanning every rule for each submitted symptom. The bounded priority queue is useful as the knowledge base grows and the interface requests only the top few. For small rule sets, a full scan and sort may be simpler; measure before adding caches or more complex structures.

## Integration and correctness notes

The service layer should validate that selected symptom IDs belong to the crop before calling the matcher, load active rules, and reuse a `RuleMatcher` until the rule set changes. It should then load problem/advice text and persist the analysis. A rule change must trigger an index refresh. Match level describes symptom overlap, not medical certainty; show matched/missing evidence and a clear no-match action. This is a transparent deterministic rule engine, not machine learning.

The demo and both test executables are configured in `apps/backend-cpp/CMakeLists.txt`. The diagnosis and learning tests have also been compiled and run directly with GCC 14.2 because CMake is unavailable in the current environment.
