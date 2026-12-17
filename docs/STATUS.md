# Project Status

> **Last updated:** 2026-12-17  
> **Active milestone:** `v0.1.0-A` — Repository Foundation & Agent Infrastructure  
> **Overall status:** In progress (Blocks 1 and 2 committed; Block 3 documentation authored, pending commit and Block 4 final verification)  
> **Branch:** `main` (local only; remote `origin` configured, **no push performed**)  
> **Latest commit:** `2a4e8f7` — `fix(tools): harden verify_rom header parsing, safety checks, and JSON output`

## Block Checkpoint (`v0.1.0-A`)

| Block | Scope | Status | Commit / Verification |
| --- | --- | --- | --- |
| 1 | Repository security (`.gitignore`, `.gitattributes`, `.githooks/pre-commit`, `tools/check_staged.py`, `tools/install_hooks.py`, `tests/test_repo_security.py`) | Done | `c95bf81`; `test_repo_security.py` 9/9 passed (24.116s); `core.hooksPath = .githooks` active |
| 2 | Fix `tools/verify_rom.py` defects + synthetic test suite (`tests/test_verify_rom.py`) | Done | `2a4e8f7`; `test_verify_rom.py` 8/8 passed (0.652s); `verify_rom.py` exited 0 on local ROM (`native_irq = 0x814B`, `rom_size_kb = 4096`) |
| 3 | AI setup (`AGENTS.md`, `GEMINI.md`), governance docs, ADRs, audit log, `THIRD_PARTY_NOTICES.md` | In progress | Pending commit |
| 4 | Final full test run, evidence log (`docs/testing/evidence-v0.1.0-A.md`), clean-tree & ROM-integrity check | Pending | Pending |

## Environment & Local State

- **OS / Shell:** Windows, PowerShell 5.1
- **Python:** 3.15.2 (stdlib only; `pytest` not installed)
- **Git:** 2.52.0.windows.1 (`core.hooksPath = .githooks` set locally)
- **Local ROM:** `EarthBound (USA).sfc` (3,145,728 bytes, untracked, git-ignored at `.gitignore:10`, untouched)
- **Local candidates:** `candidates/` (5 clones, untracked, git-ignored at `.gitignore:129`, none incorporated)

## Resume Immediately If Interrupted

1. Run `git status -sb` and `python tools/install_hooks.py --check`.
2. If Block 3 docs are untracked/modified, review and commit them on `main`.
3. Run Block 4 final checks (`python -m unittest discover -s tests -v`, `python tools/verify_rom.py`, `git ls-files`, ROM untouched check), record outputs in `docs/testing/evidence-v0.1.0-A.md`, update this file and `docs/NEXT_TASKS.md`, and commit.
4. Do **not** push and do **not** start `v0.1.0-B` without explicit user approval.
