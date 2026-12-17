# Verification Evidence — `v0.1.0-A`

- **Date:** 2026-12-17
- **Branch:** `main` (local only; no push performed)
- **Verified against commit:** `f6785b2` (all code, security rules, hooks, tests, and baseline docs)
- **Environment:** Windows (PowerShell 5.1), Python `3.15.2` (stdlib only), Git `2.52.0.windows.1`

## Executed Checks

| # | Command | Exit Code | Result Summary |
| --- | --- | --- | --- |
| 1 | `python tools/install_hooks.py` | `0` | Configured local `core.hooksPath = '.githooks'`. |
| 2 | `python tools/install_hooks.py --check` | `0` | `OK: core.hooksPath is configured to '.githooks'.` |
| 3 | `python -m unittest discover -s tests -v` | `0` | `Ran 17 tests in 20.438s — OK` (`test_repo_security.py`: 9/9; `test_verify_rom.py`: 8/8; synthetic fixtures only). |
| 4 | `python tools/check_staged.py --staged --json` | `0` | `ok: true`, `checked_count: 0`, `violation_count: 0`. |
| 5 | `$tracked = git ls-files; python tools/check_staged.py --files @tracked --repo-root . --json` | `0` | `ok: true`, `checked_count: 20`, `violation_count: 0`. |
| 6 | `python tools/verify_rom.py` | `0` | Read-only check on local `EarthBound (USA).sfc`: `3,145,728` bytes, unheadered, `HiROM (0x31)`, `FastROM=True`, `ROM=4096 KiB`, `SRAM=8 KiB`, SNES checksum `0x4048` valid, `Matches Expected: PASS`. |
| 7 | `python tools/verify_rom.py --json` | `0` | Verified 18-key JSON (`schema_version: 1`), `rom_size_kb: 4096` (no `rom_Boundary_kb`), `vectors.native_irq: "0x814B"` (was `"0x0000"` before `BUG-001` fix), `emitted_normalized_copy: null`. |
| 8 | `Get-Item "EarthBound (USA).sfc" \| Select-Object Name, Length, LastWriteTime` | `0` | `3145728` bytes, `LastWriteTime = 13/12/2026 22:15:31` (untouched). |
| 9 | `git check-ignore -v "EarthBound (USA).sfc" "candidates"` | `0` | Both matched (`.gitignore:10` and `.gitignore:129`). |
| 10 | `git ls-files -s` | `0` | 20 tracked files total; `.githooks/pre-commit` mode `100755`; zero binaries, proprietary assets, symlinks, or submodules. |
| 11 | `git branch -vv` & `git log --format="%h \| %an <%ae> \| %s%n%b---"` | `0` | Branch `main` with no upstream tracking; all commits in English, Conventional Commits, zero AI co-authorship trailers. |
| 12 | Inline Python relative Markdown link check across `*.md` and `docs/**/*.md` | `0` | `BROKEN_LINKS: []`. |

## Automated Test Breakdown (17/17 Passed)

### `tests/test_repo_security.py` (9/9)
- `test_blocks_symlink_and_submodule_index_entries` — ok
- `test_cli_json_and_files_mode` — ok
- `test_gitignore_case_sensitivity_and_nested_dirs` — ok *(caught missing `**/...` on `poc/run/` during initial run; fixed and re-verified)*
- `test_inspects_staged_blob_not_working_tree` — ok
- `test_install_hooks_configure_and_check` — ok
- `test_known_rom_hash_matches_verify_rom_constant` — ok
- `test_known_rom_hash_raw_headered_and_streaming` — ok
- `test_pre_commit_hook_end_to_end` — ok *(verified LF normalization via `.gitattributes` plus raw CRLF blob rejection via `git hash-object --no-filters`)*
- `test_pre_commit_hook_uses_lf_line_endings` — ok

### `tests/test_verify_rom.py` (8/8)
- `test_checksum_power_of_two_and_mirrored_sizes` — ok
- `test_cli_subprocess_usage_and_mismatch` — ok
- `test_copier_header_detected_for_non_24mbit_and_matches_when_verified` — ok
- `test_emit_normalized_safety_and_success` — ok
- `test_extended_header_absent_and_bounds_safety` — ok
- `test_header_fields_vectors_and_typo_fix` — ok
- `test_input_and_format_errors_with_consistent_json` — ok *(caught default-argument binding of `MAX_ROM_SIZE_BYTES` during initial run; fixed and re-verified)*
- `test_non_usa_text_output_does_not_hardcode_usa_code` — ok

## Pre-Commit Hook Execution on Real Commits

- `c95bf81`: `[pre-commit] OK: 6 staged file(s) passed security checks.`
- `2a4e8f7`: `[pre-commit] OK: 2 staged file(s) passed security checks.`
- `f6785b2`: `[pre-commit] OK: 12 staged file(s) passed security checks.`
