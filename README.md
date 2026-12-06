# Agricultural Problem Analysis and Advisory System

A course project for a transparent, rule-based crop advisory application. The intended application lets a farmer select a crop and observed symptoms, then presents likely problems with the matched and missing symptoms and expert-maintained advice. Experts maintain the knowledge base; administrators manage accounts and roles.

## Current implementation status

The repository currently contains a C++17 diagnosis-matching prototype and a static HTML shell. The matching engine demonstrates object-oriented rules, an inverted index, hash-based candidate aggregation, and bounded top-k ranking. The REST API, persistent database integration, authentication, role workflows, and interactive frontend are still being implemented. The SQL files are not yet a usable database setup. Do not treat the prototype as a real agronomic diagnosis service.

## Technology and design

- C++17 backend and diagnosis domain, built with CMake.
- HTML/CSS/JavaScript browser interface.
- SQLite is the planned local database. An initial schema and fictional seed dataset are present, but application code does not load or persist them yet.
- Diagnosis is deterministic and rule-based; it does not use machine learning.
- The matcher ranks by matched-required-symptom fraction descending, matched count descending, then rule ID ascending. Each result will show matched/missing evidence and a score.
- DSA examples for learning are kept separate from production logic and tracked in `DSA_COVERAGE.md`.

## Repository layout

```text
agri-advisory-system/
|-- apps/
|   |-- backend-cpp/       C++ diagnosis engine and API
|   `-- web/               Browser client
|-- database/
|   |-- migrations/        Database schema migrations
|   |-- seeds/             Fictional demo records
|   `-- queries/           SQL examples
|-- docs/                   Analysis, design, testing, reports, progress
|-- DSA_COVERAGE.md         DSA concept/test/complexity tracking
|-- IMPLEMENTATION_PLAN.md  Current state, milestones, decisions, verification
`-- README.md
```

## Build and run

Requirements: C++17 compiler, CMake 3.16+, SQLite development package, and (for the API) the libraries listed by the backend build configuration.

```bash
cmake -S apps/backend-cpp -B build
cmake --build build
```

Run the demo executable from the build output. The exact executable path depends on the generator (for example, `build/agri_demo` or `build/Debug/agri_demo.exe`). The demo uses fictional in-memory examples. It does not start an API or connect to a database.

The schema and fictional seed records can be inspected separately with SQLite; they are not yet wired into the C++ app:

```bash
mkdir -p data
sqlite3 data/agri-advisory.sqlite ".read database/migrations/001_initial_schema.sql" ".read database/seeds/seed-data.sql"
```

## Tests

```bash
cmake -S apps/backend-cpp -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

CTest includes the diagnosis-domain suite and the standalone DSA learning suite. The HTTP API is not implemented yet, so these tests do not cover authentication, persistence, roles, or UI integration.

The current environment lacks CMake, but both test executables were compiled and run directly with GCC 14.2. Equivalent commands are recorded in `IMPLEMENTATION_PLAN.md`.

## Safety and data

Any sample knowledge-base content must be clearly marked fictional and conservative. The application must not invent pesticide doses or claim certainty. Real advice must be maintained and reviewed by qualified agricultural experts. No credentials or secrets belong in the repository.

## Project documents

- [Requirements](docs/analysis/requirements.md)
- [Architecture](docs/design/architecture.md)
- [DSA design](docs/design/dsa-design.md)
- [DSA coverage](DSA_COVERAGE.md)
- [Implementation plan](IMPLEMENTATION_PLAN.md)
- [Completion estimate](docs/progress/completion-plan.md)

## Known limitations

The project is not yet a deployable app. The schema and fictional seeds exist, and the matching core is tested, but the REST/API layer, database repositories, account and role security, farmer/expert/admin workflows, and frontend integration remain. The diagnosis content is fictional; production advice requires agricultural expert review.
