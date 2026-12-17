# GEMINI.md — Gemini Entrypoint

Follow all rules in [AGENTS.md](AGENTS.md). Do not treat this file as a separate
policy; it adds only startup and host-environment notes for Gemini sessions.

## Session Start

1. Read [AGENTS.md](AGENTS.md), [docs/STATUS.md](docs/STATUS.md), and [docs/NEXT_TASKS.md](docs/NEXT_TASKS.md).
2. Verify repository state: `git status -sb` and `python tools/install_hooks.py --check`.
3. Stay strictly inside the active approved milestone and do not spawn subagents unless explicitly requested.
4. Load only the matching workspace skill(s) from `.agents/skills/` on demand (see below).
5. Keep `docs/STATUS.md` updated after each completed block.

## Agent Skills Strategy

Workspace skills live under `.agents/skills/<name>/SKILL.md` (open Agent Skills
layout, YAML frontmatter with `name` and `description`).

- **Discovery by toolchain (verified 2026-12-17):**
  - **Antigravity CLI (`agy` 1.6.0):** natively discovers
    `.agents/skills/*/SKILL.md` with progressive disclosure (only `name` and
    `description` are injected at startup; read the full `SKILL.md` only when
    activated).
  - **Standalone Gemini CLI (`@google/gemini-cli` 0.23.0):** does not natively
    discover `SKILL.md` files (no `skills` command or scanner in its compiled
    `dist/`). Use the table below to read only the matching `SKILL.md` on
    demand.
- **Selection rules:**
  - Read **only** the skill(s) whose trigger matches the current block. Never
    preload all skills into context.
  - Read optional subdirectories (`references/`, `scripts/`) only when a
    `SKILL.md` step requires them.
  - [AGENTS.md](AGENTS.md) remains the single source of truth; if a skill ever
    conflicts with `AGENTS.md`, `AGENTS.md` wins.

| Skill | Load when | File |
| --- | --- | --- |
| `project-continuity` | Resuming a session, branching, checkpointing `STATUS`/`NEXT_TASKS`/`BUG_REGISTRY`, committing, or closing a milestone | [SKILL.md](.agents/skills/project-continuity/SKILL.md) |
| `dependency-compliance` | Auditing `candidates/`, verifying licenses/provenance/transitive deps, updating `THIRD_PARTY_NOTICES.md`, or writing licensing ADRs | [SKILL.md](.agents/skills/dependency-compliance/SKILL.md) |
| `quality-gates` | Running hooks, security/integrity guards, link/skill validators, `unittest`, or writing milestone evidence logs | [SKILL.md](.agents/skills/quality-gates/SKILL.md) |
| `github-maintenance` | Editing `README.md`, `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md`, `.editorconfig`, templates, or `.github/workflows/` | [SKILL.md](.agents/skills/github-maintenance/SKILL.md) |
| `cpp-engineering` | Editing C++20 sources under `src/` or `tests/cpp/`, RAII ownership, warnings, or acyclic module boundaries | [SKILL.md](.agents/skills/cpp-engineering/SKILL.md) |
| `native-build` | Editing `CMakeLists.txt`, `cmake/*.cmake`, `CMakePresets.json`, `vcpkg*.json`, build scripts, or running CMake/Ninja/CTest | [SKILL.md](.agents/skills/native-build/SKILL.md) |
| `pixel-rendering` | Editing `src/presentation/`, integer scaling, nearest-neighbor sampling, PAR/DAR, 4K viewport, procedural demo, or HUD | [SKILL.md](.agents/skills/pixel-rendering/SKILL.md) |
| `platform-portability` | Editing `src/platform/`, window lifecycle, HiDPI, fullscreen modes, monotonic timing, or cross-platform contracts | [SKILL.md](.agents/skills/platform-portability/SKILL.md) |
| `release-engineering` | Staging local/release bundles under `dist/`, bundling notices, generating `SHA256SUMS.txt`, or cutting releases | [SKILL.md](.agents/skills/release-engineering/SKILL.md) |

Deferred skills (`performance-engineering`, `fidelity-testing`) are not created
yet to avoid speculative instructions; their scopes and target milestones are
registered in [docs/ROADMAP.md](docs/ROADMAP.md#agent-skills-roadmap).

## Environment Notes

- **Host shell:** Windows PowerShell 5.1 — use `;` (not `&&`/`||`) and PowerShell cmdlets; avoid POSIX flags.
- **Git hooks:** Executed by Git for Windows' bundled `/bin/sh`. Keep `.githooks/*` and `*.sh` strictly LF (enforced by `.gitattributes` and `tools/check_staged.py`).
- **Tooling baseline:** Python 3.10+ standard library only (`unittest` for tests; `pytest` is not required or installed).
- **Line endings / commits:** Global `core.autocrlf=true` may be set on the host; `.gitattributes` enforces LF in the repo. Commits must be in English, semantic, without AI co-authorship, and never pushed without authorization.
