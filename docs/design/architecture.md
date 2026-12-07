# System Architecture

## Current architecture

The repository contains a responsive farmer browser client, a C++17 diagnosis engine, a SQLite repository, and a Windows-only HTTP API adapter. The adapter connects farmer authentication, crop/symptom lookup, analysis, and history requests to the SQLite/domain layers. Expert knowledge management and administrator account management are not implemented.

```text
Browser UI (apps/web)
        |  REST/JSON API (Windows HTTP API adapter)
        v
C++ application/API layer (partially implemented)
        |
        +--> Diagnosis domain (implemented)
        |      DiagnosticRule -> RuleMatcher -> ranked RuleMatch results
        |
        +--> SQLite repository (implemented)
               local SQLite database
```

## C++ object model

- `DiagnosticRule` is an immutable domain object containing IDs and required symptom IDs. Its constructor enforces valid IDs and a non-empty symptom set.
- `RuleMatch` represents a candidate plus matched and missing symptom evidence.
- `RuleMatcher` builds an inverted index and exposes analysis as a domain service.
- `main.cpp` is a small demonstration program. It will be replaced or complemented by an API entry point when the HTTP framework is selected.

Detailed structure choices, ranking behavior, algorithm steps, and complexity are in `dsa-design.md`.

## Planned request flow

1. The API validates authentication, role, crop, and symptom IDs.
2. A repository loads active rules and constructs or refreshes the matcher when the knowledge base changes.
3. The matcher returns the top candidate rules and symptom evidence.
4. The service loads problem and advice details, persists the request/result, and returns a response.
5. The browser displays ranked results, matched/missing symptoms, and a clear no-match response.

Choose one C++ HTTP framework and one relational database before implementing these adapters. Keep persistence and transport code out of the matcher so the algorithm stays reusable and independently understandable.
