# DSA Coverage

Coverage status requires both an implementation and a relevant test. Educational examples are separate from application logic.

| Concept and level | Implementation location | Purpose and use | Tests | Complexity | Status |
|---|---|---|---|---|---|
| Dynamic array (`std::vector`), foundational | `apps/backend-cpp/src`, `apps/backend-cpp/tests/test_diagnosis.cpp` | Production rule sets and result collections. | Diagnosis tests. | Indexed access O(1); append amortized O(1); O(n) space. | Implemented and tested |
| Fixed array (`std::array`), foundational | `apps/backend-cpp/learning/src/dsa_examples.cpp` | Contrast fixed and dynamic capacity; learning only. | `learning/tests/test_dsa_examples.cpp` | Indexed access O(1), O(n) storage. | Implemented and tested |
| Linked list, foundational | None | No application need; lower priority than required concepts. | None. | Insert/delete O(1) with node, search O(n), O(n) storage. | Out of scope |
| Linear search, foundational | `apps/backend-cpp/learning/src/dsa_examples.cpp` | Search unsorted example data; learning only. | `learning/tests/test_dsa_examples.cpp`: empty, missing, duplicates. | O(n) time, O(1) extra space. | Implemented and tested |
| Binary search, foundational | `apps/backend-cpp/learning/src/dsa_examples.cpp` | Search ascending sorted data; rejects unsorted input. Learning only. | Learning tests: empty, found/missing, duplicates, unsorted. | O(n) sortedness check + O(log n) lookup; O(1) extra space. With sorted precondition, O(log n). | Implemented and tested |
| Inverted hash index, intermediate/production | `apps/backend-cpp/src/rule_matcher.cpp` | `crop -> symptom -> rule postings` narrows diagnosis candidates. | `apps/backend-cpp/tests/test_diagnosis.cpp`: matching, crop isolation, invalid inputs, no-match. | Build expected O(T) time/space; query visits selected postings and candidates. | Implemented and tested |
| Insertion sort, foundational | `apps/backend-cpp/learning/src/dsa_examples.cpp` | Teach a simple in-place sort; learning only. | Learning tests: empty, sorted, duplicates; handles reverse order. | Best O(n), average/worst O(n^2), O(1) extra space. | Implemented and tested |
| Standard production sorting, foundational | `apps/backend-cpp/src/rule_matcher.cpp` | `std::sort` orders the bounded final diagnosis list. | Diagnosis tests: ranking, tie order, repeatability. | O(k log k) comparisons plus comparator cost. | Implemented and tested |
| Stack and queue, foundational | `apps/backend-cpp/learning/src/dsa_examples.cpp` | `std::stack` LIFO and `std::queue` FIFO demonstrations; learning only. | Learning tests: empty and order. | Push/pop typical O(1); O(n) storage. | Implemented and tested |
| Tree DFS/BFS, foundational | `apps/backend-cpp/learning/src/dsa_examples.cpp` | Rooted n-ary tree preorder and level-order traversal; learning only. | Learning tests: empty tree and order. | O(n) time; DFS O(h) call stack; BFS O(w) queue. | Implemented and tested |
| Graph DFS/BFS, foundational | `apps/backend-cpp/learning/src/dsa_examples.cpp` | Adjacency-list traversal; learning only, not used for crop modeling. | Learning tests: cycle, disconnected vertex, invalid bounds. | O(V+E) time and space. | Implemented and tested |
| Bounded priority queue, intermediate/production | `apps/backend-cpp/src/rule_matcher.cpp` | Retains top-k rule matches without sorting every candidate. | Diagnosis tests: top ranking, ties, repeatability. | O(C log k) heap operations and O(k) heap space, plus score comparator cost. | Implemented and tested |

## Production score contract

Rules rank by exact `matched/required` fraction descending, then matched count descending, then ascending rule ID. The ratio comparator uses continued fractions so ordering avoids floating-point drift and cross-product overflow. The UI should show the matched/required pair and a rounded percentage. Hash iteration order must not affect results.

## Deferred scope

Linked lists and additional advanced algorithms are out of scope unless a demonstrated application need appears. Learning examples do not participate in diagnosis behavior.
