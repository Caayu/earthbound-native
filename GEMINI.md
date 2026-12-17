# GEMINI.md — Gemini Entrypoint

Follow all rules in [AGENTS.md](AGENTS.md). Do not treat this file as a separate
policy; it adds only startup and host-environment notes for Gemini sessions.

## Session Start

1. Read [AGENTS.md](AGENTS.md), [docs/STATUS.md](docs/STATUS.md), and [docs/NEXT_TASKS.md](docs/NEXT_TASKS.md).
2. Verify repository state: `git status -sb` and `python tools/install_hooks.py --check`.
3. Stay strictly inside the active approved milestone and do not spawn subagents unless explicitly requested.
4. Keep `docs/STATUS.md` updated after each completed block.

## Environment Notes

- **Host shell:** Windows PowerShell 5.1 — use `;` (not `&&`/`||`) and PowerShell cmdlets; avoid POSIX flags.
- **Git hooks:** Executed by Git for Windows' bundled `/bin/sh`. Keep `.githooks/*` and `*.sh` strictly LF (enforced by `.gitattributes` and `tools/check_staged.py`).
- **Tooling baseline:** Python 3.10+ standard library only (`unittest` for tests; `pytest` is not required or installed).
- **Line endings / commits:** Global `core.autocrlf=true` may be set on the host; `.gitattributes` enforces LF in the repo. Commits must be in English, semantic, without AI co-authorship, and never pushed without authorization.
