# Next Tasks

## Active Milestone: `v0.1.0-A`

- [x] **Block 1 — Repository security & pre-commit guard** (`c95bf81`)
  - Acceptance: `.gitignore` blocks mixed-case extensions and nested dirs under `core.ignorecase=false` and `true`; `.githooks/pre-commit` activates via `tools/install_hooks.py`; `test_repo_security.py` passes (9/9).
- [x] **Block 2 — Harden `tools/verify_rom.py` + synthetic tests** (`2a4e8f7`)
  - Acceptance: All audit defects resolved (`BUG-001`..`BUG-010`); `test_verify_rom.py` passes (8/8); read-only verification on local ROM returns exit 0 with consistent JSON.
- [ ] **Block 3 — Commit AI setup & baseline documentation**
  - Acceptance: `AGENTS.md`, `GEMINI.md`, `THIRD_PARTY_NOTICES.md`, `docs/STATUS.md`, `docs/NEXT_TASKS.md`, `docs/ROADMAP.md`, `docs/BUG_REGISTRY.md`, `docs/decisions/`, `docs/testing/README.md`, and `docs/audit/2026-12-17-initial-audit.md` are reviewed and committed on `main` with passing pre-commit hook.
- [ ] **Block 4 — Final verification & milestone closeout**
  - Acceptance:
    - `python -m unittest discover -s tests -v` exits 0 (all tests pass).
    - `python tools/install_hooks.py --check` exits 0.
    - `python tools/verify_rom.py --json` exits 0 and local ROM SHA-256/size remain unchanged and ignored.
    - `git ls-files` contains zero proprietary assets, binaries, or `candidates/` entries.
    - `git log` shows English semantic commits, no AI co-authorship, and no push performed.
    - `docs/testing/evidence-v0.1.0-A.md` and `docs/STATUS.md` are committed with a clean working tree.

## Next Milestone: `v0.1.0-B` — **BLOCKED (Awaiting User Approval)**

Do **not** execute any item below until `v0.1.0-A` is closed and the user
explicitly authorizes `v0.1.0-B`.

1. **Choose repository license**
   - Acceptance: User-approved `LICENSE` file added at repository root and referenced in an ADR.
2. **Candidate architecture & licensing evaluation**
   - Acceptance: Written comparison under `docs/audit/` evaluating `candidates/` against legal/clean-room constraints, buildability, and maintenance cost (still keeping zero unapproved code incorporated), culminating in `ADR-0003` choosing the implementation path (clean-room reimplementation vs. approved toolchain/base).
3. **Define build toolchain & CI/verification workflow**
   - Acceptance: ADR specifying language/compiler/build system (e.g., CMake) and whether to add a lightweight CI workflow running `unittest` and `check_staged.py` checks.
4. **Scope graphics test-fixture policy (no renderer yet unless approved)**
   - Acceptance: Confirm original/licensed synthetic pattern format aligned with [ADR-0002](decisions/ADR-0002-initial-graphics-direction.md).
