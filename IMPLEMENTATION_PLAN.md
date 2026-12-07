# Implementation Plan and Status

Updated 2026-12-06.

## Current state and architecture

- `apps/backend-cpp` is a C++17 domain layer and SQLite repository. `DiagnosisEngine` validates the catalog and rule references, builds an inverted symptom-to-rule index, computes matched/missing evidence, and returns deterministic results.
- Ranking is score fraction descending (`matched required symptoms / total required symptoms`), then matched count descending, then rule ID ascending. Fractions are compared without floating-point arithmetic. No-match is an empty result set, not a fabricated diagnosis.
- SQLite migration/seeds define users, crops, symptoms, problems, expert advice, rules, sessions, and analysis history. Seeds are explicitly fictional. Repository snapshots are persisted transactionally and history methods enforce farmer ownership.
- `apps/backend-cpp/src/api_server_windows.cpp` is a native Windows HTTP API server. It implements crop/symptom listing, farmer registration/login/logout, diagnosis persistence, and farmer history. Passwords use random salts and PBKDF2-HMAC-SHA256; sessions use random opaque tokens stored as SHA-256 hashes with expiration.
- `apps/web` is the responsive farmer browser UI, connected to the server contract. It provides account forms, crop/symptom selection, evidence/advice, no-match referral, history, and loading/error/empty states.
- `apps/backend-cpp/learning` contains isolated foundational DSA examples; coverage is tracked in `DSA_COVERAGE.md`.

## Milestones

### M0 - Inspect and plan — complete
- [x] Inspect current files, architecture, database, UI, build configuration, and tests.
- [x] Record actual status, implementation decisions, and verification.

### M1 - Diagnosis engine and DSA — complete
- [x] Validate crop/symptom/problem/rule relationships and input edge cases.
- [x] Implement and test inverted-index candidate lookup, deterministic ranking, matched/missing evidence, advice, duplicate symptom handling, and no-match behavior.
- [x] Add isolated, tested foundational DSA examples and maintain `DSA_COVERAGE.md`.

### M2 - Persistence and farmer API — partially complete
- [x] Add SQLite schema, indexes, fictional seed records, repository loading, transactional snapshots, and farmer history.
- [x] Add a Windows HTTP API for public catalog lookup and farmer auth/diagnosis/history routes.
- [x] Hash passwords and session tokens; enforce farmer-only saved analysis/history access in API logic.
- [x] Wire the farmer UI to API responses; current diagnosis evidence includes symptom names.
- [ ] Run a live HTTP/auth integration test. This environment returned `HttpInitialize failed: 5` (access denied), so API startup was not verified here.
- [ ] Add API-specific automated tests and precise HTTP status/error mapping (current validation/auth errors use HTTP 400).

### M3 - Farmer workflow — implemented, end-to-end runtime not verified
- [x] Create responsive farmer UI, registration/login, crop/symptom selection, ranked results, advice, no-match referral, and history rendering.
- [x] Add loading, empty, validation, and error states and avoid unsafe HTML insertion.
- [ ] Verify browser-to-API behavior with a live Windows listener and test a real browser session.

### M4 - Expert/admin workflows — deferred
- [ ] Add expert-authorized CRUD for crop, symptom, problem, advice, and diagnosis rules.
- [ ] Add admin-authorized user listing, role management, activation/deactivation, and validation.
- [ ] Add forms or an appropriately usable staff console and permission tests.
- Reason for deferral: completing these workflows safely requires validated transactional knowledge-base updates and a broader UI/API test pass. They are not represented as finished.

### M5 - Documentation and verification — partial
- [x] Document build, tests, Windows API setup, environment configuration, fictional seed data, limits, and ranking behavior in README.
- [x] Keep implementation plan and DSA coverage status accurate.
- [x] Compile API with strict GCC warnings and run diagnosis, repository, and DSA suites.
- [ ] Run CMake/CTest and live browser/API integration in an environment with CMake and permission to initialize Windows HTTP API.
- [ ] Review with agricultural experts before using real knowledge/advice.

## Decisions, assumptions, and blockers

- Preserve C++17/OOP, the current matcher, SQLite, and existing browser client; do not add a new application framework.
- The HTTP server uses Windows HTTP Server API because portable HTTP/JSON packages could not be installed in this environment. It is Windows-only and intended for local development. Setup requires an HTTP URL ACL for `http://localhost:8080/`; no TLS or public deployment is supported.
- Bootstrap administrator credentials are supplied through local `AGRI_ADMIN_USERNAME` and `AGRI_ADMIN_PASSWORD` environment variables only when the database has no active admin. No credentials are committed. Admin management routes/UI do not exist yet.
- API defaults to `data/agri-advisory.sqlite`; `AGRI_DB_PATH` can override the path. It initializes migration and idempotent fictional seed SQL on startup.
- API/UI do not supply real crop-treatment instructions. The sample advice explicitly says to consult local experts.
- Known runtime blocker in this session: `HttpInitialize` returned Windows error 5 before the listener could be exercised. No escalation to run the server with elevated rights was attempted.

## Verification commands and results

Verified on 2026-12-06 using GCC 14.2 / MSYS2 UCRT64:

- API executable compiled with `-std=c++17 -Wall -Wextra -Werror -pedantic`, linking SQLite, OpenSSL Crypto, and Windows HTTP API.
- Diagnosis tests passed.
- SQLite repository tests passed, including detailed history reads and farmer-only access checks.
- DSA learning tests passed.
- `node --check apps/web/app.js` passed.
- SQLite migration + seed smoke check previously passed, reporting 2 crops, 2 rules, and 2 advice records.
- Live server smoke test attempted; startup stopped at `HttpInitialize failed: 5` (access denied).
- CMake/CTest not run because CMake is unavailable in this environment.

Commands for a complete local Windows verification:

```powershell
cmake -S apps/backend-cpp -B build
cmake --build build
ctest --test-dir build --output-on-failure
node --check apps/web/app.js
```

See `README.md` for local API URL ACL, environment, and UI startup instructions.
