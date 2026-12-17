# GEMINI.md — Gemini & Antigravity Entrypoint

Follow all rules in [AGENTS.md](AGENTS.md). Do not treat this file as a separate
policy; it adds only Gemini-specific startup, skill-discovery, and host notes.

## Session Start

1. Read [AGENTS.md](AGENTS.md), [docs/STATUS.md](docs/STATUS.md),
   [docs/NEXT_TASKS.md](docs/NEXT_TASKS.md), and [docs/HANDOFF.md](docs/HANDOFF.md)
   (when resuming from another agent).
2. Run `git status -sb` and `python tools/install_hooks.py --check`.
3. Load only the matching workspace skill(s) from `.agents/skills/` on demand.
4. Keep `docs/STATUS.md` updated after each completed block and refresh
   `docs/HANDOFF.md` before ending a session or handing off across agents.

## Agent Skills Strategy

Canonical workspace skills live under `.agents/skills/<name>/SKILL.md` (open
Agent Skills layout; see [ADR-0006](docs/decisions/ADR-0006-multi-agent-interoperability.md)
for cross-agent interoperability with Claude Code and Codex).

- **Discovery by toolchain:**
  - **Antigravity CLI (`agy` `1.6.0`):** natively discovers
    `.agents/skills/*/SKILL.md` with progressive disclosure (verified live).
  - **Standalone Gemini CLI (`@google/gemini-cli`):** newer upstream releases
    scan `.agents/skills/` and `.gemini/skills/`; locally verified `0.23.0` has
    no native `SKILL.md` scanner, so it uses the fallback index below.
- **Selection rules:** Read **only** the skill(s) whose trigger matches the
  active block (never preload all skills). Edit canonical files under
  `.agents/skills/` and run `python tools/sync_agent_skills.py` to keep
  `.claude/skills/` synchronized. [AGENTS.md](AGENTS.md) always wins on conflict.

| Skill | Load when | File |
| --- | --- | --- |
| `project-continuity` | Resuming a session, branching, checkpointing `STATUS`/`NEXT_TASKS`/`BUG_REGISTRY`/`HANDOFF`, committing, or closing a milestone | [SKILL.md](.agents/skills/project-continuity/SKILL.md) |
| `dependency-compliance` | Auditing `candidates/`, verifying licenses/provenance/transitive deps, updating `THIRD_PARTY_NOTICES.md`, or writing licensing ADRs | [SKILL.md](.agents/skills/dependency-compliance/SKILL.md) |
| `quality-gates` | Running hooks, security/integrity guards, link/skill validators, `unittest`, `ctest`, or writing milestone evidence logs | [SKILL.md](.agents/skills/quality-gates/SKILL.md) |
| `github-maintenance` | Editing `README.md`, `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md`, `.editorconfig`, templates, or `.github/workflows/` | [SKILL.md](.agents/skills/github-maintenance/SKILL.md) |
| `cpp-engineering` | Editing C++20 sources under `src/` or `tests/cpp/`, RAII ownership, warnings, or acyclic module boundaries | [SKILL.md](.agents/skills/cpp-engineering/SKILL.md) |
| `native-build` | Editing `CMakeLists.txt`, `cmake/*.cmake`, `CMakePresets.json`, `vcpkg*.json`, build scripts, or running CMake/Ninja/CTest | [SKILL.md](.agents/skills/native-build/SKILL.md) |
| `pixel-rendering` | Editing `src/presentation/`, integer scaling, nearest-neighbor sampling, PAR/DAR, 4K viewport, procedural demo, or HUD | [SKILL.md](.agents/skills/pixel-rendering/SKILL.md) |
| `platform-portability` | Editing `src/platform/`, window lifecycle, HiDPI, fullscreen modes, monotonic timing, or cross-platform contracts | [SKILL.md](.agents/skills/platform-portability/SKILL.md) |
| `release-engineering` | Staging local/release bundles under `dist/`, bundling notices, generating `SHA256SUMS.txt`, or cutting releases | [SKILL.md](.agents/skills/release-engineering/SKILL.md) |
| `performance-engineering` | Measuring P50/P95/P99 frametimes, jitter, VSync pacing across refresh rates, or hot-path allocation hygiene | [SKILL.md](.agents/skills/performance-engineering/SKILL.md) |
| `fidelity-testing` | Validating integer scaling (1080p–8K), 8:7 PAR, zero blur/shimmer/tear, deterministic hashes, or future differential tests | [SKILL.md](.agents/skills/fidelity-testing/SKILL.md) |

All 11 planned workspace skills are active; see
[docs/ROADMAP.md](docs/ROADMAP.md#agent-skills-roadmap).

## Environment Notes

- **Host shell:** Windows PowerShell 5.1 — use `;` (not `&&`/`||`) and PowerShell cmdlets; avoid POSIX flags.
- **Git hooks:** Executed by Git for Windows' bundled `/bin/sh`. Keep `.githooks/*` and `*.sh` strictly LF.
- **Tooling baseline:** Python 3.10+ standard library only (`unittest`; `pytest` not required). Keep personal overrides in git-ignored `.gemini/settings.local.json`.
