# Project Completion Plan

**Project:** Agricultural Problem Analysis and Advisory System
**Planning estimate:** 190-280 person-hours, including contingency
**Suggested target:** 230-240 person-hours for a course-ready release
**Scope basis:** Requirements in `docs/analysis/requirements.md`; rule-based web application with farmer, expert, and administrator roles.

## 1. Current state and planning assumptions

The repository contains requirements and other planning documents, SQL drafts, UML images, and a starter HTML page. A C++17 object-oriented rule matching component is now implemented as a standalone demo; account management, HTTP API, database integration, frontend workflows, and most other features remain to be built. This estimate therefore does not assume that the listed features already work.

Plan for one developer or a small team with C++17/OOP, SQL, HTML/CSS/JavaScript, and Git experience. The baseline uses the C++17 backend, browser frontend, relational database, and REST/JSON boundary. Choose one database (PostgreSQL or MySQL) and one C++ HTTP framework before API implementation; do not try to support both databases in the first release. Use a manageable expert-reviewed sample knowledge base. No photo diagnosis, machine learning, weather service, mobile app, production hosting, or formal security audit is included.

Person-hours are effort, not elapsed calendar time. At 15 focused hours per week, 190-280 hours is about 13-19 weeks; at 25 hours per week, about 8-12 weeks. Parallel work can reduce elapsed time after interface contracts are agreed, but does not remove integration effort.

## 2. Scope and release priorities

### Required course-ready release

- Farmer registration, sign-in/out, role-aware authorization, profile basics, and safe password storage.
- Crop and relevant symptom selection; reject empty or invalid submissions.
- Match expert-authored rules, rank results by match level, return explanation and treatment/prevention advice, and handle no-match cases clearly.
- Persist analyses and selected symptoms; let farmers view their own history and details.
- Expert knowledge-base management for crops, symptoms, problems, advice, and rules, with validation and safe deletion behavior.
- Administrator user/role management and access to monitoring views required by the course.
- Responsive, clear frontend; database constraints; useful error handling; setup instructions; demonstrable test evidence.

### Defer if schedule is tight

Profile/password-change refinements, history deletion, advanced filtering, statistics dashboards, second language, feedback, PDF/print export, and production hosting. These are lower priority than the core analysis workflow, authorization, persistence, and demonstrated tests. Confirm with the instructor before dropping any required rubric item.

## 3. Work breakdown and effort

| Phase | Main work and completion evidence | Estimate |
|---|---|---:|
| 0. Kickoff and repository audit | Confirm rubric, team roles, database/HTTP-framework choice, build/run conventions, and usable existing assets. Record decisions and acceptance checklist. | 8-12 h |
| 1. Requirements and design | Resolve ambiguities; define API payloads/errors, role matrix, schema, rule scoring/tie behavior, wireframes, and data provenance. Update architecture and trace requirements to tests. | 12-18 h |
| 2. Database foundation | Implement normalized schema, keys/constraints/indexes; ordered initial migration; repeatable sample seed data; documented local setup. Verify clean install and referential integrity. | 12-18 h |
| 3. Backend foundation and security | Extend the CMake project; select and integrate a C++ HTTP framework; establish REST/error/validation conventions; implement account lifecycle, authentication, password hashing, role authorization, and service/repository boundaries. | 30-42 h |
| 4. Core advisory and knowledge base | Implement crops/symptoms/problems/advice/rules CRUD; validate rule links; implement deterministic match scoring and no-match behavior; persist analysis snapshots/history; enforce farmer ownership and expert/admin access. | 32-46 h |
| 5. Frontend experience | Build accessible responsive screens for sign-in/registration, crop/symptom selection, result/advice, history/detail, expert knowledge management, and admin user management; connect APIs and handle loading/empty/error states. | 35-50 h |
| 6. Integration and quality | Run acceptance flows end-to-end; test role boundaries, invalid input, rule matching edge cases, persistence, responsive layout, and database setup; fix defects; record results and known limitations. | 25-38 h |
| 7. Release and handover | Clean setup from README, demo seed accounts/data, user/setup manual, final report/presentation, screenshots, known-issues list, and rehearsal. | 12-18 h |
| Contingency | Reserve for framework setup, unclear requirements, integration defects, and course feedback. Use only against recorded issues. | 24-38 h |
| **Total** | **Course-ready release, no optional expansion** | **190-280 h** |

Estimates assume the team can make decisions promptly. If the framework, database, or authentication approach is new to the team, use the upper end and keep the contingency.

## 4. Dependency order and milestones

1. **M0 - Scope agreed:** rubric mapped to required/deferred features; stack and ownership decided.
2. **M1 - Design approved:** schema, endpoint contract, role matrix, scoring rules, and screens agreed. This unblocks backend and frontend work.
3. **M2 - Thin vertical slice works:** one seeded crop and a rule can be submitted from the browser, matched by backend, and returned from the database. This proves the stack early.
4. **M3 - Core farmer flow works:** account, crop/symptom selection, ranked result/advice, no-match response, and saved history work end to end.
5. **M4 - Maintenance and roles work:** expert can manage the knowledge base; admin can manage users; server rejects unauthorized access.
6. **M5 - Release candidate:** all high-priority requirements have passing evidence; clean setup and demo rehearsal succeed; report/manual are complete.

Do not build many disconnected screens or endpoints before the vertical slice. Agree API contracts first, then backend and frontend can proceed in parallel.

## 5. Suggested weekly schedule (single developer, around 20 hours/week)

| Week | Focus | Exit checkpoint |
|---|---|---|
| 1 | Audit, rubric, stack decisions, architecture/API/schema draft | M0 and M1 decisions recorded |
| 2 | Database migration/seed; CMake build and matcher demo; frontend shell | Clean local build and defined integration contract |
| 3 | Authentication, registration/login, roles, first API integration | Protected endpoint respects roles |
| 4 | Knowledge-base schema/API and deterministic rule matcher | Seeded analysis returns correct ranked result |
| 5 | Persist analyses/history; finish farmer analysis and history APIs | M3 backend flow demonstrated |
| 6 | Farmer UI and end-to-end integration | Farmer flow works in browser |
| 7 | Expert management UI/API and validation | Expert updates rule and next analysis reflects it |
| 8 | Admin flow, authorization checks, error/empty states | M4 role flows demonstrated |
| 9 | Integration review, requirement-based tests, bug fixes | High-priority acceptance evidence collected |
| 10 | Accessibility/responsive pass, setup/docs, demo data and rehearsal | M5 release candidate |
| 11-14 | Contingency and instructor feedback; optional features only after required scope | Final course submission |

This schedule is a planning baseline, not a promise; hours and team availability determine elapsed duration. For a team, assign parallel work only after M1 contracts are stable, with one owner for integration and release.

## 6. Requirement acceptance checklist

- A new farmer can register, authenticate, and sign out; password data is never stored in plain text.
- Farmer, expert, and administrator permissions are enforced by the backend, including direct API requests.
- Crop selection limits symptoms to those relevant to that crop; empty symptom submission is rejected.
- Matching is deterministic and documented. Results are ranked consistently, show matched symptom count/level, and include cause/treatment/prevention advice.
- No matching rule returns an understandable next step rather than an empty or misleading diagnosis.
- Each analysis and its inputs/results are persisted; a farmer can access only their own history.
- Experts can create/edit knowledge records and valid rules; invalid links are rejected and used records cannot be deleted unsafely.
- Administrators can perform the required user/role operations; deactivated accounts cannot sign in.
- Database can be initialized from documented migration and seed commands; constraints protect data integrity.
- High-priority requirements have linked test cases and recorded outcomes; critical defects are fixed or clearly disclosed.
- README setup works from a clean checkout; demo credentials are clearly marked as demo-only; no real secrets are committed.
- Presentation and report describe actual implemented behavior and known limitations.

## 7. Risks and responses

| Risk | Response |
|---|---|
| Requirements are broad for the available time | Confirm course rubric in week 1; prioritize the required release; defer low-priority items visibly. |
| Existing starter code is empty or incompatible | Audit immediately; prove the stack with a vertical slice in week 2. |
| Incorrect agricultural guidance damages trust | Use a small expert-reviewed dataset, cite sources, show uncertainty/match basis, and make clear when to consult an expert. |
| Rule scoring produces ambiguous ties or weak matches | Decide and document scoring/tie/no-match thresholds before coding; test edge cases with experts. |
| Frontend and backend drift | Publish endpoint shapes and error format at M1; integrate continuously. |
| Credentials or role checks are unsafe | Use established framework security and password hashing; test authorization server-side; keep secrets in local environment configuration. |
| Database changes break team environments | Use numbered migrations and seed data; avoid undocumented manual schema edits. |
| Final documentation is delayed | Capture decisions/screenshots as features land; reserve phase 7 explicitly. |

## 8. Weekly tracking and change control

At the start of each week, select work that fits available hours and assign one owner. At the end, record actual hours, completed evidence, open defects, blockers, and estimate changes in `daily-log.md`. If remaining effort exceeds available time, reduce optional scope before compressing authorization, data integrity, end-to-end integration, or required acceptance evidence. Update this plan when the rubric or stack decisions change.
