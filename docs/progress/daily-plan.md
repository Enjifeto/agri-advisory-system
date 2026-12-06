# Weekly Execution Plan

Use this as the short tracking view. The detailed scope, estimates, dependencies, acceptance checklist, and risks are in `completion-plan.md`.

| Week | Planned work | Done when |
|---|---|---|
| 1 | Audit repository and course rubric; choose framework/database; assign owners; settle required versus deferred scope. | Stack, rubric checklist, and acceptance criteria recorded. |
| 2 | Complete schema/API/UI design; create initial migration and seed data; make backend build and frontend shell run. | Clean setup works and the vertical slice has a defined contract. |
| 3 | Add account registration/login, password hashing, roles, and protected API examples. | Authentication and server-side role checks work. |
| 4 | Build knowledge-base API and rule matching; define ranking, ties, and no-match behavior. | Seeded crop/symptoms produce expected ranked advice. |
| 5 | Save analyses and selected symptoms; add history/detail and ownership rules. | Farmer analysis-to-history path works in API. |
| 6 | Build farmer screens and integrate analysis/history APIs. | Farmer flow works end to end in browser. |
| 7 | Build expert knowledge-base management and validation. | Expert-created rule affects later analysis. |
| 8 | Build admin user/role management; finish access/error/empty states. | Farmer, expert, and admin workflows are demonstrated. |
| 9 | Verify requirements, integration, security boundaries, invalid inputs, and responsive behavior; fix critical defects. | High-priority acceptance checks have recorded results. |
| 10 | Clean-checkout setup, manual/report/presentation, demo dataset, screenshots, rehearsal. | Release candidate can be run and demonstrated by another team member. |
| 11+ | Use contingency for defects/course feedback; optional features only when required scope is complete. | Final submission matches rubric and known limitations are documented. |

## Daily log convention

For each work session, add a dated entry to `daily-log.md` with: planned task, actual hours, result/evidence, blockers or defects, and next action. Track person-hours; for a team, note each person's hours or provide a total with names.
