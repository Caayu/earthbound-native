# Verification Evidence — `v0.1.0-B`

- **Date:** 2026-12-17
- **Branch:** `feat/v0.1.0-b-project-foundation` (branched from `main` at `94519a8`; local only, **no push or merge performed**)
- **Verified against commit:** `ff99ace` (all code, skills, audits, license, ADRs, validators, tests, CI workflow, README, and public templates; followed by this closeout commit)
- **Environment:** Windows (PowerShell 5.1), Python `3.15.2` (stdlib only; `PyYAML` and `pytest` not installed), Git `2.52.0.windows.1`, Antigravity CLI (`agy` `1.6.0`), standalone Gemini CLI (`@google/gemini-cli` `0.23.0`)

## Executed Checks

| # | Command | Exit Code | Result Summary |
| --- | --- | --- | --- |
| 1 | `python tools/install_hooks.py --check` | `0` | `OK: core.hooksPath is configured to '.githooks'.` |
| 2 | `python tools/check_staged.py --tracked --repo-root . --json` | `0` | `mode: "tracked"`, `ok: true`, `checked_count: 43`, `violation_count: 0` (all index blobs, `100755` hook mode, LF policy, `.gitignore`, required protection files). |
| 3 | `python tools/check_staged.py --staged --repo-root . --json` | `0` | `mode: "staged"`, `ok: true`, `checked_count: 0`, `violation_count: 0`. |
| 4 | `python tools/check_docs_links.py --repo-root . --json` | `0` | `ok: true`, `checked_files: 25`, `checked_links: 109`, `issue_count: 0` (relative files, anchors, and `file://` URI check). |
| 5 | `python tools/check_skills.py --repo-root . --json` | `0` | `ok: true`, `skill_count: 4`, `issue_count: 0` (`dependency-compliance` 68 lines / 248 chars, `github-maintenance` 68 lines / 244 chars, `project-continuity` 60 lines / 238 chars, `quality-gates` 69 lines / 261 chars). |
| 6 | `python -m unittest discover -s tests -v` | `0` | `Ran 24 tests in 21.469s — OK` (`test_repo_security.py`: 10/10, `test_verify_rom.py`: 8/8, `test_check_docs_links.py`: 3/3, `test_check_skills.py`: 3/3; synthetic fixtures only). |
| 7 | Inline Python YAML sanity check across `.github/**/*.yml` | `0` | All 4 files (`.github/workflows/ci.yml`, `ISSUE_TEMPLATE/{bug_report,feature_request,config}.yml`) passed UTF-8, LF (no CR), no tab indentation, and trailing newline checks. |
| 8 | `python -c "import importlib.util; print('PyYAML installed:', importlib.util.find_spec('yaml') is not None)"` | `0` | `PyYAML installed: False` (recorded in Limitations below). |
| 9 | `python tools/verify_rom.py` | `0` | Read-only check on local `EarthBound (USA).sfc`: `3,145,728` bytes, unheadered, `HiROM (0x31)`, `FastROM=True`, `ROM=4096 KiB`, `SRAM=8 KiB`, SNES checksum `0x4048` valid, `Matches Expected: PASS`. |
| 10 | `Get-Item "EarthBound (USA).sfc" \| Select-Object Name, Length, LastWriteTime` | `0` | `3145728` bytes, `LastWriteTime = 13/12/2026 22:15:31` (identical to `v0.1.0-A`; untouched). |
| 11 | `git check-ignore -v "EarthBound (USA).sfc" "candidates"` | `0` | Both matched (`.gitignore:10` and `.gitignore:129`). |
| 12 | `git ls-files -s` & `git ls-files --eol` | `0` | `43` tracked files; only `.githooks/pre-commit` is mode `100755`, all others `100644`; zero symlinks (`120000`), zero submodules (`160000`), `Non-LF count: 0`. |
| 13 | `git branch -vv` & `git log 94519a8..HEAD --format="%h \| %an <%ae> \| %s%n%b---"` | `0` | `feat/v0.1.0-b-project-foundation` has no upstream tracking; `main` remains at `94519a8 [origin/main]`; all 5 commits in English, Conventional Commits, zero AI co-authorship trailers. |
| 14 | Inline Python scan of `@google/gemini-cli` `0.23.0` `dist/` & `agy --version` / `gemini --version` | `0` | `agy` `1.6.0` supports native `.agents/skills/*/SKILL.md` discovery; `@google/gemini-cli` `0.23.0` returned `0` matches for `SKILL.md`/`.agents/skills`/`.gemini/skills`/`activate_skill`/`enableSkills`/`skillManager` and has no `skills` subcommand. |

## Agent Skills Discovery Validation & Usage

### Discovery Validation

1. **Deterministic structural validation:** `python tools/check_skills.py --repo-root .`
   exited `0` validating all 4 skills under `.agents/skills/<name>/SKILL.md` and
   confirming synchronization with the fallback table in [GEMINI.md](../../GEMINI.md).
2. **Live runtime discovery (`agy` `1.6.0`):** Immediately after Block 1 created
   `.agents/skills/*/SKILL.md`, the active Antigravity CLI (`agy` `1.6.0`) session
   automatically registered all 4 skills (`dependency-compliance`,
   `github-maintenance`, `project-continuity`, `quality-gates`) in its system
   `<skills>` catalog, injecting only `name`, absolute path, and `description`
   without preloading `SKILL.md` bodies (confirming progressive disclosure).
3. **Standalone Gemini CLI (`@google/gemini-cli` `0.23.0`):** Confirmed no native
   `SKILL.md` scanner exists in version `0.23.0`; `GEMINI.md` provides a concise
   on-demand lookup table so it loads only the matching `SKILL.md`.

### Skills Effectively Used in `v0.1.0-B`

| Skill | Origin | Used For |
| --- | --- | --- |
| `agy-customizations` | Built-in (`agy` `1.6.0`) | Verified workspace customization layout, `.agents/skills/*/SKILL.md` discovery, and frontmatter rules before choosing the directory structure. |
| `project-continuity` | Workspace (`.agents/skills/`) | Branching from `94519a8`, sequential execution, per-block `STATUS.md`/`NEXT_TASKS.md` checkpoints, incremental Conventional Commits, and milestone closeout. |
| `dependency-compliance` | Workspace (`.agents/skills/`) | Read-only audit of all 5 `candidates/` clones (`docs/audit/2026-12-17-candidate-audit.md`), `THIRD_PARTY_NOTICES.md` update, and `ADR-0004`. |
| `quality-gates` | Workspace (`.agents/skills/`) | Validator/test execution, `BUG-014` tracking, ROM isolation check, and authoring this evidence log. |
| `github-maintenance` | Workspace (`.agents/skills/`) | `README.md`, `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md`, `.editorconfig`, `.github/ISSUE_TEMPLATE/*`, `.github/PULL_REQUEST_TEMPLATE.md`, and `.github/workflows/ci.yml`. |

The 7 deferred skills (`cpp-engineering`, `native-build`, `pixel-rendering`,
`platform-portability`, `release-engineering`, `performance-engineering`,
`fidelity-testing`) were **not** created or used in `v0.1.0-B`; they are
scheduled in [docs/ROADMAP.md](../ROADMAP.md#agent-skills-roadmap).

## Automated Test Breakdown (24/24 Passed)

- **`tests/test_repo_security.py` (10/10):** All 9 tests from `v0.1.0-A` plus
  `test_tracked_mode_checks_integrity_and_regressions` (verifying `--tracked`
  pass, `hook_not_executable`, `forbidden_extension`, `gitignored_file_tracked`,
  `symlink_blocked`, `unapproved_submodule`, and `missing_protection_file`).
- **`tests/test_verify_rom.py` (8/8):** All 8 header/checksum/copier/JSON/CLI/
  `--emit-normalized` tests passed.
- **`tests/test_check_docs_links.py` (3/3):** `test_valid_links_anchors_and_code_exclusions`,
  `test_detects_broken_links_anchors_escape_and_file_uri`, `test_cli_json_and_error_exit_code`.
- **`tests/test_check_skills.py` (3/3):** `test_valid_skill_passes`,
  `test_detects_invalid_metadata_crlf_sections_and_drift`, `test_cli_validates_repository_skills`.

## Pre-Commit Hook Execution on Real Commits

- `e6f350d`: `[pre-commit] OK: 8 staged file(s) passed security checks.`
- `2942213`: `[pre-commit] OK: 4 staged file(s) passed security checks.`
- `d535ed6`: `[pre-commit] OK: 6 staged file(s) passed security checks.`
- `d770245`: `[pre-commit] OK: 13 staged file(s) passed security checks.`
- `ff99ace`: `[pre-commit] OK: 11 staged file(s) passed security checks.`

## Known Limitations & Pending Remote Verification

1. **GitHub Actions not yet run remotely:** Because `git push` and merge require
   explicit user approval, `.github/workflows/ci.yml` has not yet executed on
   `ubuntu-latest`, `windows-latest`, or `macos-latest` runners (nor on Python
   `3.10`). The `README.md` CI badge will render live status for `main` after
   merge.
2. **POSIX hook execution (`BUG-014`):** `_init_temp_repo` now calls
   `chmod(0o755)` on `.githooks/pre-commit`, and `check_staged.py --tracked`
   enforces mode `100755`, but actual Linux/macOS execution awaits the first
   remote CI run.
3. **YAML parser / `actionlint`:** Neither `PyYAML` nor `actionlint` is
   installed locally; `.github/**/*.yml` files were validated for UTF-8, LF line
   endings, absence of tabs, and trailing newlines plus manual inspection.
4. **Uninitialized submodules in `candidates/`:** Eight submodules across local
   ignored clones (`1` in `BrianPugh-earthbound`, `1` in `EarthBoundRecomp`,
   `6` in `snesrecomp`) were not initialized or fetched; zero candidate code was
   incorporated.
5. **Remote metadata & release state:** GitHub `licenseInfo` remains `null` until
   pushed/merged to `main`. `v0.1.0-B` changes remain under `[Unreleased]` in
   `CHANGELOG.md`, and no Git tag has been created.
