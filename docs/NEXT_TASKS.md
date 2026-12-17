# Next Tasks

## Completed Milestone: `v0.1.0-A`

All four blocks completed and verified on `main` at commit `94519a8`
(see [docs/testing/evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md)).

## Active Milestone: `v0.1.0-B` — Professional Repository, Technical Foundation & Agent Skills

Branch: `feat/v0.1.0-b-project-foundation` (branched from `main` / `94519a8`).
Do **not** push, merge, or advance to `v0.1.0-C` without explicit user approval.

- [x] **Block 1 — Branch & Agent Skills infrastructure**
  - Acceptance: `.agents/skills/{project-continuity,dependency-compliance,quality-gates,github-maintenance}/SKILL.md` created; `GEMINI.md` documents verified discovery (`agy` 1.6.0 vs `@google/gemini-cli` 0.23.0) and selection strategy; `docs/ROADMAP.md` registers all 11 skills (4 active, 7 deferred); committed on `feat/v0.1.0-b-project-foundation` with passing pre-commit hook.
- [ ] **Block 2 — Candidate licensing & provenance audit**
  - Acceptance: `docs/audit/2026-12-17-candidate-audit.md` documents all 5 `candidates/` repos (URLs, full SHAs, licenses, provenance, transitive deps, submodules, embedded binaries/screenshots, required permissions, verdicts); `THIRD_PARTY_NOTICES.md` updated; zero candidate code incorporated.
- [ ] **Block 3 — Repository license & ADRs (`ADR-0003`, `ADR-0004`)**
  - Acceptance: User-approved MIT `LICENSE` (`Copyright (c) 2026 Caayu`, original works only) at repo root; `ADR-0003` covers C++ standard, toolchain, build system, dependency management, testing strategy, future module layout, cross-platform strategy, and graphics backend selection criteria; `ADR-0004` records the MIT license decision and third-party boundary; `docs/decisions/README.md` updated.
- [ ] **Block 4 — Verification tooling & GitHub Actions CI**
  - Acceptance: `tools/check_staged.py --tracked` inspects all tracked index blobs (including `100755` on `.githooks/*`, symlinks, submodules, `.gitignore`, LF); `tools/check_docs_links.py` validates internal Markdown links and anchors; `tools/check_skills.py` validates `.agents/skills/*/SKILL.md`; unit tests added and passing; `.github/workflows/ci.yml` configured for Windows, Linux, and macOS; `docs/testing/README.md` updated.
- [ ] **Block 5 — `README.md` & public repository files**
  - Acceptance: English `README.md` covers all required sections with only real workflow badge(s) and zero invented features/screenshots/benchmarks; `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md`, `.editorconfig`, `.github/ISSUE_TEMPLATE/*`, and `.github/PULL_REQUEST_TEMPLATE.md` added and consistent.
- [ ] **Block 6 — Full local verification & Agent Skills discovery check**
  - Acceptance: `install_hooks.py --check`, `check_staged.py --staged`, `check_staged.py --tracked`, `check_docs_links.py`, `check_skills.py`, and `unittest` all exit `0`; `agy` CLI discovery of the 4 workspace skills is verified; local ROM remains untouched and git-ignored.
- [ ] **Block 7 — Evidence log & milestone closeout**
  - Acceptance: `docs/testing/evidence-v0.1.0-B.md`, `docs/STATUS.md`, `docs/NEXT_TASKS.md`, and `docs/ROADMAP.md` updated and committed; executable `v0.1.0-C` next step defined (still gated); clean working tree; zero AI co-authorship; no push or merge performed.

## Next Milestone: `v0.1.0-C` — **BLOCKED (Awaiting User Approval)**

Defined in detail upon closing `v0.1.0-B`. Do **not** start before explicit user
approval.
