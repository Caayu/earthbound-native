---
name: project-continuity
description: >-
  Manage session recovery, block checkpoints, milestone boundaries, and
  incremental commits. Activate when starting a session, switching branches,
  completing a task block, updating STATUS/NEXT_TASKS/BUG_REGISTRY, or closing
  out a milestone.
---

<!-- GENERATED ADAPTER: edit .agents/skills/project-continuity/SKILL.md and run `python tools/sync_agent_skills.py` -->

# Project Continuity

Follow repository policy in [AGENTS.md](../../../AGENTS.md). Do not duplicate its
rules here; execute the continuity workflow below strictly on top of it.

## Activation

- **Use when:** resuming from a checkpoint, starting a new branch, finishing a
  verified block, recording a discovered bug, updating milestone plans, or
  preparing a milestone closeout.
- **Skip when:** performing isolated read-only lookups that make no repository
  or state changes.

## Procedure

1. **Orient minimally:** Read `AGENTS.md`, `GEMINI.md` (or `CLAUDE.md` when
   running Claude Code), [docs/STATUS.md](../../../docs/STATUS.md),
   [docs/NEXT_TASKS.md](../../../docs/NEXT_TASKS.md), and
   [docs/HANDOFF.md](../../../docs/HANDOFF.md). Load only the ADRs, audits,
   or bug entries tied to the active block.
2. **Verify workspace state:** Run `git status -sb`, `git log -n 5 --oneline`,
   and `python tools/install_hooks.py --check`. Confirm the active branch and
   commit match the approved starting point.
3. **Respect milestone gates:** Execute one block sequentially unless the user
   explicitly authorizes parallel work. Stop at milestone boundaries; never
   advance without verified exit criteria and explicit user approval.
4. **Persist after every completed block:**
   - Update `docs/STATUS.md` (date, active branch, block table with commit hash
     and verified result, and immediate resume instructions).
   - Update `docs/NEXT_TASKS.md` checkboxes and objective acceptance criteria
     when tasks finish or scope changes.
   - Update `docs/BUG_REGISTRY.md` only with verified defects and fix commits.
   - Update [docs/HANDOFF.md](../../../docs/HANDOFF.md) before pausing, handing
     off across agents, or closing a milestone (never reference private agent
     transcripts).
5. **Commit cleanly:** Inspect `git status -sb` and `git diff --cached`. Stage
   explicit paths only, write an English Conventional Commit message with zero
   AI co-authorship trailers, and confirm the pre-commit hook runs cleanly.

## Constraints

- Never push (`git push`), merge, tag, or rewrite history without explicit user
  authorization.
- Never bypass `.githooks/pre-commit` (`--no-verify`) or force-stage ignored
  files (`git add -f`).
- Do not write scratch or temporary files into tracked paths; use the system
  temp directory.

## Acceptance Criteria

- `git status -sb` is clean on the intended branch (no stray untracked files).
- `docs/STATUS.md` accurately lists every completed block, its commit hash or
  closeout marker, and a single-step resume command sequence.
- `git log -n 5 --format="%h %s%n%b"` shows Conventional Commits in English and
  zero `Co-Authored-By:` AI trailers.
