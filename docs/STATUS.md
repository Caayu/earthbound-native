# Project Status

> **Last updated:** 2026-12-17  
> **Active milestone:** `v0.1.0-B` — Professional Repository, Technical Foundation & Agent Skills *(Completed — awaiting push/merge approval)*  
> **Overall status:** Ready for review — awaiting explicit user approval to push/merge `feat/v0.1.0-b-project-foundation` into `main` and to authorize `v0.1.0-C`  
> **Branch:** `feat/v0.1.0-b-project-foundation` (local only; **no push or merge performed**; `main` unchanged at `94519a8`)  
> **Last verified code/docs commit:** `ff99ace` (plus final `v0.1.0-B` evidence/status closeout commit at `HEAD`)  
> **Approved repository license:** `MIT` (exclusively for original code, tools, and docs; copyright holder `Caayu`; see `LICENSE` and [ADR-0004](decisions/ADR-0004-repository-license.md))

## Block Checkpoint (`v0.1.0-B`)

| Block | Scope | Status | Commit / Verification |
| --- | --- | --- | --- |
| 1 | Branch `feat/v0.1.0-b-project-foundation` + 4 active Agent Skills + `GEMINI.md` strategy + `docs/ROADMAP.md` 11-skill table | Done | `e6f350d`; pre-commit 8/8 passed |
| 2 | Candidate license & provenance audit (`docs/audit/2026-12-17-candidate-audit.md`) + `THIRD_PARTY_NOTICES.md` update | Done | `2942213`; pre-commit 4/4 passed; 0/5 candidates incorporated |
| 3 | MIT `LICENSE`, `ADR-0003` (technical foundation), `ADR-0004` (license decision), `docs/decisions/README.md` | Done | `d535ed6`; pre-commit 6/6 passed |
| 4 | `check_staged.py --tracked`, `check_docs_links.py`, `check_skills.py`, unit tests, `.gitattributes`, `.github/workflows/ci.yml` | Done | `d770245`; pre-commit 13/13 passed; `BUG-014` fixed |
| 5 | English `README.md`, `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md`, `.editorconfig`, GitHub issue/PR templates | Done | `ff99ace`; pre-commit 11/11 passed |
| 6 | Full local verification suite & `agy` Agent Skills discovery check | Done | Verified on `ff99ace`: `unittest` 24/24 (21.469s), `check_staged --tracked` 43/43, `check_docs_links` 109/109 (25 files), `check_skills` 4/4, live `agy` `1.6.0` discovery |
| 7 | `docs/testing/evidence-v0.1.0-B.md` & final milestone closeout | Done | `HEAD`; see [evidence-v0.1.0-B.md](testing/evidence-v0.1.0-B.md) |

## Environment & Local State

- **OS / Shell:** Windows, PowerShell 5.1
- **Python:** `3.15.2` (stdlib only; `pytest` and `PyYAML` not installed)
- **Git:** `2.52.0.windows.1` (`core.hooksPath = .githooks` set locally)
- **Agent CLIs:** `agy` `1.6.0` (native `.agents/skills/*/SKILL.md` discovery with progressive disclosure verified live); `@google/gemini-cli` `0.23.0` (no native `SKILL.md` discovery; uses `GEMINI.md` index fallback)
- **Native host tools observed (not used in `v0.1.0-B`):** CMake `4.3.4`, Ninja `1.13.2`, Visual Studio 2022 Community & Visual Studio 18 Community (not yet on default PATH), Rust/Cargo present
- **Remote repository:** `https://github.com/Caayu/earthbound-native.git` (visibility `PUBLIC`; `main` at `94519a8`; CI workflow & `LICENSE` pending push/merge)
- **Local ROM:** `EarthBound (USA).sfc` (3,145,728 bytes, `LastWriteTime = 13/12/2026 22:15:31`, untracked, git-ignored at `.gitignore:10`, untouched)
- **Local candidates:** `candidates/` (5 clones, untracked, git-ignored at `.gitignore:129`, none incorporated)

## Resume Immediately If Interrupted

1. Run `git status -sb`, `git log -n 6 --oneline`, and `python tools/install_hooks.py --check`.
2. `v0.1.0-B` is complete on `feat/v0.1.0-b-project-foundation`. Read [docs/NEXT_TASKS.md](NEXT_TASKS.md) and confirm explicit user approval before pushing/merging to `main` or starting `v0.1.0-C`.
