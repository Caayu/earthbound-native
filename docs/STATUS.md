# Project Status

> **Last updated:** 2026-12-17  
> **Active milestone:** `v0.1.0-B` — Professional Repository, Technical Foundation & Agent Skills *(In Progress)*  
> **Overall status:** Executing `v0.1.0-B` sequentially on `feat/v0.1.0-b-project-foundation` (base: `main` at `94519a8`)  
> **Branch:** `feat/v0.1.0-b-project-foundation` (local only; **no push or merge performed**)  
> **Previous milestone:** `v0.1.0-A` completed on `main` (`94519a8`, synced with `origin/main`; see [evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md))  
> **Approved repository license:** MIT (exclusively for original code, tools, and docs; copyright holder `Caayu`; approved by user on 2026-12-17)

## Block Checkpoint (`v0.1.0-B`)

| Block | Scope | Status | Commit / Verification |
| --- | --- | --- | --- |
| 1 | Branch `feat/v0.1.0-b-project-foundation` + 4 active Agent Skills + `GEMINI.md` strategy + `docs/ROADMAP.md` 11-skill table | Done | `e6f350d`; pre-commit 8/8 passed |
| 2 | Candidate license & provenance audit (`docs/audit/2026-12-17-candidate-audit.md`) + `THIRD_PARTY_NOTICES.md` update | Done | `2942213`; pre-commit 4/4 passed; 0/5 candidates incorporated |
| 3 | MIT `LICENSE`, `ADR-0003` (technical foundation), `ADR-0004` (license decision), `docs/decisions/README.md` | Done | `d535ed6`; pre-commit 6/6 passed |
| 4 | `check_staged.py --tracked`, `check_docs_links.py`, `check_skills.py`, unit tests, `.gitattributes`, `.github/workflows/ci.yml` | Done | `d770245`; pre-commit 13/13 passed; `unittest` 24/24 passed (21.683s); `BUG-014` fixed |
| 5 | English `README.md`, `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md`, `.editorconfig`, GitHub issue/PR templates | Done | Pending commit (this checkpoint) |
| 6 | Full local verification suite & `agy` Agent Skills discovery check | Pending | — |
| 7 | `docs/testing/evidence-v0.1.0-B.md` & final milestone closeout | Pending | — |

## Environment & Local State

- **OS / Shell:** Windows, PowerShell 5.1
- **Python:** `3.15.2` (stdlib only; `pytest` not installed)
- **Git:** `2.52.0.windows.1` (`core.hooksPath = .githooks` set locally)
- **Agent CLIs:** `agy` `1.6.0` (native `.agents/skills/*/SKILL.md` discovery); `@google/gemini-cli` `0.23.0` (no native `SKILL.md` discovery; uses `GEMINI.md` index fallback)
- **Native host tools observed (not used in `v0.1.0-B`):** CMake `4.3.4`, Ninja `1.13.2`, Visual Studio 2022 Community & Visual Studio 18 Community (not yet on default PATH), Rust/Cargo present
- **Remote repository:** `https://github.com/Caayu/earthbound-native.git` (visibility `PUBLIC`, `licenseInfo: null` prior to push)
- **Local ROM:** `EarthBound (USA).sfc` (3,145,728 bytes, untracked, git-ignored at `.gitignore:10`, untouched)
- **Local candidates:** `candidates/` (5 clones, untracked, git-ignored at `.gitignore:129`, none incorporated)

## Resume Immediately If Interrupted

1. Run `git status -sb`, `git log -n 5 --oneline`, and `python tools/install_hooks.py --check`.
2. Ensure you are on `feat/v0.1.0-b-project-foundation` and continue with the next `Pending` block in [docs/NEXT_TASKS.md](NEXT_TASKS.md).
