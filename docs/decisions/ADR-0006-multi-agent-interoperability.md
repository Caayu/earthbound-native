# ADR-0006: Multi-Agent Interoperability (Gemini, Claude Code & Codex)

- **Status:** Accepted
- **Date:** 2026-12-17
- **Milestone:** `v0.1.0-C`

## Context

Contributors and local sessions may alternate between **Gemini / Antigravity CLI**,
**Claude Code**, and **OpenAI Codex**. Each tool loads a slightly different
entrypoint file, skill directory, or project config format. Without a single
source of truth, deterministic skill sync, and a shared handoff file,
repository rules drift across agents, symlinks break Windows compatibility and
[ADR-0001](ADR-0001-repository-security-and-pre-commit.md) guards (`120000`
blocked), and context is wasted re-reading transcripts or re-investigating
completed steps.

## Decision

### 1. Single Source of Truth & Lean Entrypoints

- **[AGENTS.md](../../AGENTS.md)** remains the sole authoritative source of
  governance rules (safety/IP, context recovery, checkpointing, token budget,
  ADRs, testing, and Git conventions). It stays compact (`<= 32 KiB`) to remain
  within Codex's default `project_doc_max_bytes` cap.
- **[GEMINI.md](../../GEMINI.md)** is a lean (`<= 200` lines) Gemini/Antigravity
  entrypoint linking `AGENTS.md`, hosting the fallback skill index for older
  `gemini-cli` (`0.23.0`), and recording host shell notes.
- **[CLAUDE.md](../../CLAUDE.md)** is a lean (`<= 200` lines) Claude Code
  entrypoint importing `@AGENTS.md` via Claude Code's native file-import syntax
  and documenting only Claude-specific skill-adapter and config paths.
- **OpenAI Codex** loads `AGENTS.md` natively; no separate `CODEX.md` file is
  created.
- Neither `GEMINI.md` nor `CLAUDE.md` may duplicate shared governance sections
  from `AGENTS.md` (enforced by `tools/check_skills.py`).

### 2. Canonical Skills & Deterministic Symlink-Free Adapters

Official project-level skill discovery across the target CLIs:

| Agent CLI | Entrypoint | Official Skill Path | Strategy Here |
| --- | --- | --- | --- |
| Antigravity CLI (`agy` `1.6.0`) | `AGENTS.md`, `GEMINI.md` | `.agents/skills/<name>/SKILL.md` | Native (verified live) |
| Gemini CLI (`@google/gemini-cli`) | `GEMINI.md` | `.agents/skills/` / `.gemini/skills/` (modern); none in `0.23.0` | Native on modern releases; `GEMINI.md` table fallback for `0.23.0` |
| OpenAI Codex (`codex-cli` `0.178.0`) | `AGENTS.md` | `.agents/skills/<name>/SKILL.md` | Native (verified live: 9/9 skills via `codex debug prompt-input`) |
| Claude Code (`claude` `2.1.352`) | `CLAUDE.md` (`@AGENTS.md`) | `.claude/skills/<name>/SKILL.md` | Deterministic generated adapter via `tools/sync_agent_skills.py` |

- **`.agents/skills/<name>/SKILL.md`** is the single canonical implementation of
  every workspace skill.
- **`tools/sync_agent_skills.py`** (Python 3.10+ stdlib only) deterministically
  generates `.claude/skills/<name>/SKILL.md` as plain UTF-8 LF files (no
  symlinks, same directory depth so relative `../../../` links resolve
  identically), placing a `<!-- GENERATED ADAPTER: ... -->` comment immediately
  after the YAML frontmatter.
- Stale directories, extra files, drift, and symlinks inside `.claude/skills/`
  are rejected by `tools/sync_agent_skills.py --check` and
  `tools/check_skills.py` (which run in CI).

### 3. Universal Cross-Agent Handoff

- **[docs/HANDOFF.md](../HANDOFF.md)** defines the compact cross-agent resume
  contract containing ten required sections: branch & commit, stage objective,
  completed work, work in progress, modified files, architectural decisions,
  tests & checks executed, known errors, blockers, and recommended next action.
- Any agent resuming work reads `AGENTS.md`, its entrypoint (if applicable),
  `docs/STATUS.md`, `docs/NEXT_TASKS.md`, and `docs/HANDOFF.md` instead of
  relying on another agent's private transcript. Handoff entries link to
  existing evidence logs and ADRs rather than duplicating them.

### 4. Minimal, Safe Project-Scoped Configurations

- **[.claude/settings.json](../../.claude/settings.json)** (official Claude Code
  schema) contains only conservative `permissions.deny` rules mirroring
  `AGENTS.md` (blocking `.env*`, `.sfc`/`.smc` read/edit/write, `git push`,
  `--no-verify`, and `git add -f`/`--force`).
- **[.codex/config.toml](../../.codex/config.toml)** (official Codex project
  config, applied only when the repository is trusted) sets conservative
  defaults (`approval_policy = "on-request"`, `sandbox_mode = "workspace-write"`,
  `project_doc_max_bytes = 32768`).
- No `.gemini/settings.json` is added because defaults already load `GEMINI.md`.
- **Forbidden in tracked agent configs (enforced by validator):** pinned models
  or reasoning-effort locks, credentials/API keys, `apiKeyHelper`/`env` secrets,
  wildcard `allow` rules, sandbox/approval bypasses, and absolute user/machine
  paths. Global user configs (`~/.claude`, `~/.codex`, `~/.gemini`) are never
  modified.
- Personal local overrides (`.claude/settings.local.json`, `CLAUDE.local.md`,
  `AGENTS.override.md`, `.gemini/settings.local.json`) are git-ignored.

## Consequences

- Switching between Gemini, Claude Code, and Codex mid-milestone requires zero
  manual transcript copying and imposes minimal initial token overhead.
- Editing a skill requires updating only `.agents/skills/<name>/SKILL.md` and
  running `python tools/sync_agent_skills.py`; CI rejects any un-synced edits.
- `.claude/skills/` adds small generated mirror files in Git (9 concise Markdown
  files, ~2 KiB each) as an explicit trade-off to avoid symlinks on Windows and
  preserve strict `ADR-0001` symlink rejection.
