# Agricultural Problem Analysis and Advisory System

A course project for a transparent, deterministic, rule-based crop advisory application. Farmers select a crop and observed symptoms; the system ranks matching expert-maintained rules, shows matched and missing required symptoms, and displays the advice attached to each rule. Results are guidance, not a guaranteed diagnosis.

## Current implementation

- C++17 diagnosis engine with a crop-scoped inverted symptom-to-rule index, deterministic ranking, evidence, and advice.
- SQLite schema, fictional seed data, and repository for loading the knowledge base and saving farmer-owned history snapshots.
- Windows-only HTTP API (`apps/backend-cpp/src/api_server_windows.cpp`) for health, crop/symptom lookup, farmer register/login/logout, diagnosis, and farmer history. Passwords use salted PBKDF2-HMAC-SHA256; sessions are opaque, hashed, and expiring.
- Responsive browser farmer interface in `apps/web`.
- Isolated, tested foundational DSA examples tracked in `DSA_COVERAGE.md`.

Expert knowledge management and administrator account/role management endpoints and screens are not implemented. No production agricultural knowledge is included: all seed content is fictional and deliberately conservative.

## Build

Requirements: Windows, C++17 compiler, CMake 3.16+, SQLite development library, and OpenSSL development library. On non-Windows platforms, the diagnosis engine, repository, demo, and tests can build, but the native HTTP API target is not available.

```powershell
cmake -S apps/backend-cpp -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Run locally on Windows

Run once in an elevated PowerShell to grant the current Windows account permission to register the local URL prefix:

```powershell
netsh http add urlacl url=http://localhost:8080/ user="$env:USERDOMAIN\$env:USERNAME"
```

Open a normal PowerShell in the repository root. Set a local bootstrap admin password in the environment (minimum 12 characters); do not put credentials in source control. This account is for setup only; administrator management workflows are not implemented yet.

```powershell
$env:AGRI_ADMIN_USERNAME = "local-admin"
$env:AGRI_ADMIN_PASSWORD = Read-Host "Set a local demo password"
# Optional; default is data/agri-advisory.sqlite
$env:AGRI_DB_PATH = "data/agri-advisory.sqlite"
.\build\Debug\agri_api.exe
```

The API initializes the schema and idempotent fictional seed data when it starts. Start the browser UI in another PowerShell:

```powershell
python -m http.server 3000 --directory apps/web
```

Visit `http://localhost:3000`. The frontend calls `http://localhost:8080/api`. The `agri_api` executable path may differ by CMake generator (for example `build/agri_api.exe` with a single-configuration generator).

Health check: `http://localhost:8080/health`. This minimal server is for local development only; it has no TLS, production deployment configuration, rate limiting, or expert/admin management interface. Do not expose it to a public network.

## Tests

```powershell
cmake -S apps/backend-cpp -B build
cmake --build build
ctest --test-dir build --output-on-failure
node --check apps/web/app.js
```

The C++ suites cover diagnosis rules, SQLite persistence/ownership constraints, and isolated DSA examples. The API has been compiled with strict GCC warnings; a live HTTP/authentication integration test is not yet available. Build and test commands/results for the current development environment are recorded in `IMPLEMENTATION_PLAN.md`.

## Data, ranking, and safety

Rules are ranked by matched/required symptom fraction descending, then matched count descending, then rule ID ascending. The ratio comparison avoids floating-point ordering; scores and ties are deterministic. A valid symptom selection with no matching rule returns no results and asks the farmer to consult a qualified agricultural expert. Inputs are validated and repeated symptom IDs are deduplicated.

Seed records are fictional software examples, not agronomic advice. Real treatment and prevention content must be reviewed and maintained by qualified local experts. The application does not generate pesticide recommendations or dosages.

## Repository layout

```text
apps/backend-cpp/   C++ diagnosis, SQLite repository, tests, DSA learning module, Windows API
apps/web/           Browser farmer workflow
database/           SQLite migration, fictional seed data, sample queries
docs/               Requirements, design, testing, reports, and progress
DSA_COVERAGE.md     Concept, purpose, implementation, tests, complexity, and status
IMPLEMENTATION_PLAN.md
```
