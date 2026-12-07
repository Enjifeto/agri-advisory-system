# Implementation Plan

## Current state and architecture

- The selected application stack is a C++17 domain/backend, CMake build, browser client, and SQLite persistence with a REST/JSON boundary planned.
- `apps/backend-cpp` now contains immutable `DiagnosticRule` objects, validated crop/symptom/problem/advice catalog composition (`DiagnosisEngine`), an inverted symptom-to-rule index, hash-based candidate aggregation, bounded top-k ranking, matched/missing evidence, score percentage, and associated advice.
- The browser file remains a static HTML shell. No HTTP API, authentication, role system, or functional farmer/expert/admin UI exists yet.
- C++ SQLite repository code now loads active crops/symptoms/problems/advice/rules, writes analysis/result snapshots transactionally, and lists a farmer's history IDs. Repository tests load the real migration/seeds, analyze, persist, check duplicate handling, and enforce farmer-only history writes/reads.
- `database/migrations/001_initial_schema.sql` defines SQLite users, knowledge-base, session, and history tables. `database/seeds/seed-data.sql` contains explicitly fictional, conservative examples. The SQL files were loaded together in SQLite and returned 2 crops, 2 rules, and 2 advice records with no foreign-key errors.
- `apps/backend-cpp/learning` contains isolated examples for arrays/vector, linear/binary search, insertion sort, stack/queue, tree DFS/BFS, and graph DFS/BFS. `DSA_COVERAGE.md` tracks level, purpose, tests, complexity, and status. Linked list is intentionally out of scope.
- GCC 14.2, SQLite 3.46 CLI/development headers, OpenSSL headers/libs, and Windows HTTP API headers are present. CMake is absent. HTTP/JSON libraries are not installed. MSYS2 package mirror downloads stalled with zero-byte partial files; CMake/Boost/JSON and minimal HTTP/JSON install attempts did not complete. Cache cleanup recovered temp space.

## Milestones and task checklist

### M0 - Repository assessment and plan
- [x] Inspect source, docs, SQL, frontend, build tools, and current behavior.
- [x] Record state, decisions, milestones, blockers, and build/test commands.

### M1 - Diagnosis domain and DSA progression
- [x] Validate catalog IDs and relationships, duplicate rule IDs, crop-specific symptoms, duplicate selected symptoms, unknown input, empty input, and no-match behavior.
- [x] Return deterministic scores, matched/missing evidence, problem, and advice.
- [x] Add dependency-free domain and learning tests; direct GCC builds pass.
- [x] Implement/test foundational DSA examples separately; update `DSA_COVERAGE.md`.
- [x] Demonstrate fictional advice only; no pesticide/dosage guidance.

### M2 - Persistence and REST API
- [x] Add SQLite schema, foreign keys/indexes, session/history tables, and fictional sample seed records.
- [x] Smoke-load migration and seeds through SQLite CLI.
- [x] Add SQLite repository for catalog loading and transactional analysis/history writes.
- [x] Add repository tests and verify database integration directly with GCC 14.2 and SQLite.
- [ ] Add HTTP server and JSON request/response handling.
- [ ] Implement registration/login/logout, established password hashing, opaque expiring sessions, roles, and access-controlled analysis history.
- [ ] Implement expert knowledge-base management and admin user/role management endpoints.
- **Blocker:** maintained HTTP/JSON dependencies are not installed and package downloads from configured MSYS2 mirrors stalled. Native Windows HTTP API is available but would make the server Windows-specific and impose HTTP URL ACL setup; select that fallback only if a portable dependency cannot be provided.

### M3 - Farmer workflow
- [ ] Implement crop/symptom UI, diagnosis submission, ranked evidence/advice, no-match guidance, and private history.
- [ ] Add loading/empty/validation/error states, responsive layout, semantic labels, and keyboard support.
- [ ] Connect UI to the API and verify ownership controls.

### M4 - Expert/admin workflows
- [ ] Add validated forms for crop/symptom/problem/advice/rule maintenance.
- [ ] Add user/role administration and deactivation.
- [ ] Verify authorization through API requests, not only UI visibility.

### M5 - Release verification and documentation
- [ ] Install/provide build dependencies and run CMake/CTest.
- [ ] Add API, persistence, authorization, and UI tests when those modules exist.
- [ ] Document complete setup, configuration, DB initialization, run/test, demo accounts, and real limitations.
- [ ] Push verified changes after completion, as requested.

## Decisions and assumptions

- Preserve C++17/OOP and the matcher; learning-only algorithms remain separate from production.
- Production ranking: exact `matched/required` fraction descending, matched count descending, then ascending rule ID. Fractions use a continued-fraction comparison, avoiding floating-point ranking and cross-product overflow. UI score is matched/required plus a rounded percentage.
- Duplicate symptom input is deduplicated. Unknown crop/symptom IDs and empty symptom submissions are validation errors. A valid selection with no matching rule returns an empty result for a clear expert-referral response.
- Every rule references known crop/problem IDs and symptoms belonging to its crop; problems used by rules need advice.
- Demo crop/problem/advice records are fictional, clearly labeled, conservative, and contain no chemical/dosage instructions.
- No real credentials or secrets are stored. A first-admin setup mechanism must use local environment configuration, never a committed password.
- Do not hand-write an HTTP or general JSON parser merely to avoid dependency installation. Select a supported HTTP/JSON dependency or obtain approval for a platform-specific native server before continuing M2.

## Verification commands and current results

CMake/CTest (configured but not runnable here because CMake is missing):

```powershell
cmake -S apps/backend-cpp -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Direct diagnosis tests (GCC 14.2):

```powershell
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I apps/backend-cpp/include apps/backend-cpp/src/diagnostic_rule.cpp apps/backend-cpp/src/diagnosis_engine.cpp apps/backend-cpp/src/rule_matcher.cpp apps/backend-cpp/tests/test_diagnosis.cpp -o diagnosis_tests.exe
.\diagnosis_tests.exe
```

Direct DSA learning tests:

```powershell
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I apps/backend-cpp/learning/include apps/backend-cpp/learning/src/dsa_examples.cpp apps/backend-cpp/learning/tests/test_dsa_examples.cpp -o dsa_learning_tests.exe
.\dsa_learning_tests.exe
```

Direct SQLite repository test (SQLite development package required):

```powershell
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I apps/backend-cpp/include apps/backend-cpp/src/diagnostic_rule.cpp apps/backend-cpp/src/diagnosis_engine.cpp apps/backend-cpp/src/rule_matcher.cpp apps/backend-cpp/src/sqlite_database.cpp apps/backend-cpp/src/sqlite_repository.cpp apps/backend-cpp/tests/test_repository.cpp -lsqlite3 -o repository_tests.exe
.\repository_tests.exe
```

SQL smoke check:

```powershell
sqlite3 :memory: ".read database/migrations/001_initial_schema.sql" ".read database/seeds/seed-data.sql" "PRAGMA foreign_key_check;" "SELECT (SELECT count(*) FROM crops), (SELECT count(*) FROM diagnostic_rules), (SELECT count(*) FROM advice);"
```

Results on 2026-12-06: diagnosis tests passed; DSA learning tests passed; repository tests passed; C++ demo built and printed ranked scores/evidence/advice; SQL migration+seed loaded and reported `2|2|2`. CMake/CTest and all API/UI behavior remain unverified because those layers are not implemented and CMake/dependencies are unavailable.
