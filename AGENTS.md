# AGENTS.md — Repository Rules for AI Agents

This file is the single source of truth for agent workflow and safety rules in
`earthbound-native`. Keep other docs free of duplicated rules; link here instead.

## 1. Non-Negotiable Safety & IP Rules

- **Never** modify, move, rename, distribute, extract into tracked paths, or
  version-control the original ROM (`EarthBound (USA).sfc`) or any proprietary
  game asset (patches, saves, states, dumps, SPC/BRR/CHR/PAL blobs, sprites).
- **Never** incorporate third-party code or assets without first verifying the
  license, updating [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), and
  recording an ADR when introducing a dependency or architectural reuse.
- Treat `candidates/` as strictly local, git-ignored reference clones. Do not
  copy files from `candidates/` or stage submodules/gitlinks without approval.
- **Never** bypass `.githooks/pre-commit` (`--no-verify`) or force-stage ignored
  files (`git add -f`). Ensure hooks are active via `python tools/install_hooks.py --check`.
- Any future tracked binary fixture (e.g., original pixel-art test image) must
  be original or verifiably licensed and allowlisted via ADR (see
  [ADR-0001](docs/decisions/ADR-0001-repository-security-and-pre-commit.md)).

## 2. Session Context Recovery

At the start of every session, read **only** what is required to orient:

1. This file (`AGENTS.md`).
2. [docs/STATUS.md](docs/STATUS.md) — latest checkpoint, commit, and resume point.
3. [docs/NEXT_TASKS.md](docs/NEXT_TASKS.md) — approved next task and acceptance criteria.
4. [docs/HANDOFF.md](docs/HANDOFF.md) — cross-agent resume summary (when continuing from another agent or interrupted session).
5. Only the specific ADR, bug entry, or source file touched by the active task.

Run `git status -sb` and `python tools/install_hooks.py --check` before editing.

## 3. Checkpointing & Recovery

- Work **sequentially** unless the user explicitly authorizes parallel work or
  subagents. Respect milestone boundaries; do not start the next milestone
  without explicit user approval (see [docs/ROADMAP.md](docs/ROADMAP.md)).
- Persist progress after **every** completed block by updating
  [docs/STATUS.md](docs/STATUS.md) (and [docs/NEXT_TASKS.md](docs/NEXT_TASKS.md) /
  [docs/BUG_REGISTRY.md](docs/BUG_REGISTRY.md) when changed), and refresh
  [docs/HANDOFF.md](docs/HANDOFF.md) before ending a session or closing a
  milestone so any agent can resume without re-reading prior transcripts.
- Never write temporary files into tracked paths; use system temp directories.

## 4. Context & Token Budget

- Avoid recursive directory dumps, especially inside `candidates/` or `.git/`.
- Read only the relevant line ranges or files needed for the current task.
- Prefer one focused shell command over repeated exploratory commands.
- Keep docs concise, single-purpose, and non-redundant. Update existing files in
  place instead of creating parallel summaries.
- Summarize large test outputs to counts, durations, exit codes, and any failure
  details; store permanent milestone logs under `docs/testing/`.

## 5. Architecture Decision Records (ADRs)

- Record durable technical, security, licensing, or scope decisions under
  [docs/decisions/](docs/decisions/README.md) before or alongside implementing them.
- Supersede rather than silently rewrite accepted ADRs.
- Initial graphics direction is governed by
  [ADR-0002](docs/decisions/ADR-0002-initial-graphics-direction.md); keep
  renderer changes strictly inside the active approved milestone.

## 6. Acceptance Criteria, Testing & Evidence

- Every task in [docs/NEXT_TASKS.md](docs/NEXT_TASKS.md) must have objective,
  verifiable acceptance criteria (command + expected outcome).
- **No claims of success without execution.** Never state that a fix, hook, or
  test suite passes unless you ran it after the latest edit and observed a clean
  exit code. If something was not run or failed, say so explicitly.
- Automated tests must use synthetic fixtures (or original/licensed assets for
  future graphics tests), never the original ROM. See [docs/testing/README.md](docs/testing/README.md).
- Record exact commands, exit codes, and summaries in a milestone evidence file
  under `docs/testing/` (e.g., `evidence-v0.1.0-A.md`) before closing a milestone.

## 7. Git & Commit Conventions

- Work on `main` unless explicitly asked to use another branch.
- Inspect every file (`git status`, `git diff --cached`) before staging and committing.
- Make small, focused, semantic commits using Conventional Commits in **English**
  (e.g., `chore(security): ...`, `fix(tools): ...`, `docs: ...`, `test: ...`).
- **No AI co-authorship** trailers (no `Co-Authored-By:` for AI assistants).
- **Never push** (`git push`), create tags/releases, or rewrite published history
  without explicit user authorization.
