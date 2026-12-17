# CLAUDE.md — Claude Code Entrypoint

@AGENTS.md

Do not duplicate shared governance rules here; [AGENTS.md](AGENTS.md) is the
single source of truth and takes precedence if anything conflicts.

## Session Start

1. Read [docs/STATUS.md](docs/STATUS.md), [docs/NEXT_TASKS.md](docs/NEXT_TASKS.md),
   and [docs/HANDOFF.md](docs/HANDOFF.md) (when resuming from another agent).
2. Run `git status -sb` and `python tools/install_hooks.py --check`.
3. Load only the skill matching the active task; update `docs/STATUS.md` and
   `docs/HANDOFF.md` when handing off or completing a milestone.

## Claude Code Configuration & Skills

- **Skills (generated adapters):** Claude Code discovers project skills under
  `.claude/skills/<name>/SKILL.md` with progressive disclosure. Canonical
  sources live strictly in `.agents/skills/<name>/SKILL.md`. **Never** edit
  `.claude/skills/` directly; edit `.agents/skills/<name>/SKILL.md` and run
  `python tools/sync_agent_skills.py` (no symlinks; verified in CI).
- **Shared settings:** [.claude/settings.json](.claude/settings.json) holds
  conservative repository-wide `permissions.deny` rules only (no pinned models,
  credentials, or machine-specific paths). Keep personal overrides in
  git-ignored `.claude/settings.local.json` or `CLAUDE.local.md`.
- **Host environment:** Windows PowerShell 5.1 (use `;`, not `&&`/`||`, and
  avoid POSIX flags).
