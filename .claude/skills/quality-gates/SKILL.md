---
name: quality-gates
description: >-
  Run repository verification suites, security guards, hook checks, and
  documentation/skill validators, and record milestone evidence. Activate before
  closing a block or milestone, after editing tools/tests/hooks/CI/docs, or
  before reporting any check as passing.
---

<!-- GENERATED ADAPTER: edit .agents/skills/quality-gates/SKILL.md and run `python tools/sync_agent_skills.py` -->

# Quality Gates

Follow testing and evidence rules in [AGENTS.md](../../../AGENTS.md) and
[docs/testing/README.md](../../../docs/testing/README.md).

## Activation

- **Use when:** validating changes to `tools/`, `tests/`, `.githooks/`,
  `.gitignore`, `.gitattributes`, `.github/`, `.agents/`, or `docs/`, and before
  completing a milestone or claiming any fix passes.
- **Skip when:** reading files for orientation before making edits (except the
  baseline `install_hooks.py --check`).

## Procedure

1. **Confirm hook activation:**
   - Run `python tools/install_hooks.py --check` (exit `0`).
2. **Run security and content guards:**
   - Inspect staged changes: `python tools/check_staged.py --staged --json`
     (exit `0`, `violation_count: 0`).
   - Inspect tracked repository index (including `100755` hook mode, LF line
     endings, `.gitignore` rules, symlinks, submodules, and required protection
     files): `python tools/check_staged.py --tracked --repo-root . --json`
     (exit `0`, `violation_count: 0`).
3. **Run documentation and skills validators:**
   - Execute `python tools/check_docs_links.py --repo-root .` (exit `0`).
   - Execute `python tools/check_skills.py --repo-root .` (exit `0`).
4. **Run automated test suites:**
   - Execute `python -m unittest discover -s tests -v` (exit `0`).
   - Keep all automated fixtures synthetic and created inside temporary
     directories; never touch a local ROM in tests.
5. **Check ROM isolation (at milestone closeout when a local ROM exists):**
   - Verify `.githooks/pre-commit` keeps mode `100755` and LF line endings via
     `git ls-files -s` and `git ls-files --eol`.
   - Confirm the local ROM remains untracked, git-ignored
     (`git check-ignore -v`), and unmodified (size and timestamp unchanged);
     optional read-only `python tools/verify_rom.py`.
6. **Re-run after the last edit and log evidence:**
   - Never rely on stale test runs from before the final edit.
   - For milestone closeout, record exact commands, exit codes, durations, test
     counts, and commit hashes in `docs/testing/evidence-<milestone>.md`.

## Constraints

- No claims of success without execution and an observed `0` exit code.
- If a check was skipped, failed, or could not run locally (e.g., remote CI OS
  runners), report that limitation explicitly.
- Keep verification tooling dependent only on Python 3.10+ stdlib and Git; do
  not introduce paid services or unapproved third-party packages.
- On Windows PowerShell 5.1, use `;` rather than `&&` or `||` and avoid POSIX
  flags.

## Acceptance Criteria

- Every executed gate returns exit `0` after the latest edit, with zero security
  violations and zero failing tests.
- Tracked tree contains zero binaries, proprietary assets, symlinks (`120000`),
  or unapproved submodules (`160000`).
- Milestone evidence file (when closing a milestone) captures all commands, exit
  codes, and summarized results.
