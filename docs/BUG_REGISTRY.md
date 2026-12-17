# Bug Registry

Tracks defects discovered during audits, reviews, and testing. Update status
only after verifying the fix with an executed test.

Statuses: `Open` | `In Progress` | `Fixed` | `Won't Fix`

| ID | Severity | Component | Summary | Status | Fix Commit | Verified By |
| --- | --- | --- | --- | --- | --- | --- |
| `BUG-001` | High | `tools/verify_rom.py` | `native_irq` vector read from unused `0xFFEC` instead of `0xFFEE` (reported `0x0000` instead of `0x814B` on EarthBound USA). | Fixed | `2a4e8f7` | `test_verify_rom.py::test_header_fields_vectors_and_typo_fix`; local ROM check |
| `BUG-002` | Medium | `tools/verify_rom.py` | JSON key typo `"rom_Boundary_kb"` instead of `"rom_size_kb"`. | Fixed | `2a4e8f7` | `test_verify_rom.py::test_header_fields_vectors_and_typo_fix` |
| `BUG-003` | Medium | `tools/verify_rom.py` | Unbounded shifts `1 << rom_size_code` and `1 << sram_size_code` produced huge integers on malformed headers (e.g., `0xFF`). | Fixed | `2a4e8f7` | `test_verify_rom.py::test_extended_header_absent_and_bounds_safety` |
| `BUG-004` | Medium | `tools/verify_rom.py` | Extended header (`0xFFB0..0xFFBF`) parsed unconditionally even when `developer_id != 0x33`. | Fixed | `2a4e8f7` | `test_verify_rom.py::test_extended_header_absent_and_bounds_safety` |
| `BUG-005` | Medium | `tools/verify_rom.py` | Checksum fallback used raw `sum(rom)` for non-24-Mbit ROMs instead of power-of-two tail mirroring. | Fixed | `2a4e8f7` | `test_verify_rom.py::test_checksum_power_of_two_and_mirrored_sizes` |
| `BUG-006` | Medium | `tools/verify_rom.py` | 512-byte copier header detection only matched exact 24 Mbit (`3,145,728` + `512`) images, misreading other bank-aligned headered ROMs. | Fixed | `2a4e8f7` | `test_verify_rom.py::test_copier_header_detected_for_non_24mbit_and_matches_when_verified` |
| `BUG-007` | High | `tools/verify_rom.py` | Unhandled exceptions on truncated/empty/huge files, directory input misreported as missing, exit code `2` collided with `argparse`, `--json` omitted output on errors, and `emitted_normalized_copy` was inconsistently omitted. | Fixed | `2a4e8f7` | `test_verify_rom.py::test_input_and_format_errors_with_consistent_json`, `test_cli_subprocess_usage_and_mismatch` |
| `BUG-008` | High | `tools/verify_rom.py` | `--emit-normalized` emitted unverified mismatched ROMs, overwrote existing destinations silently, lacked `os.path.samefile` and `.gitignore`/`.git` checks, created stray parent dirs on failure, and re-read source file (TOCTOU). | Fixed | `2a4e8f7` | `test_verify_rom.py::test_emit_normalized_safety_and_success` |
| `BUG-009` | Low | `tools/verify_rom.py` | Text output hardcoded `SNS-<game_code>-USA` regardless of region and omitted `rom_size_kb` and emitted copy path. | Fixed | `2a4e8f7` | `test_verify_rom.py::test_non_usa_text_output_does_not_hardcode_usa_code`, `test_emit_normalized_safety_and_success` |
| `BUG-010` | Low | `tools/verify_rom.py` | Unused `EXPECTED_USA_SHA1`/`MD5`/`CRC32` constants, incomplete `map_mode`/`rom_type` decoding, missing `usedforsecurity=False` on legacy SHA-1/MD5 digests, and trailing NULs left in `title`. | Fixed | `2a4e8f7` | `test_verify_rom.py` (8/8); `verify_rom.py --json` |
| `BUG-011` | High | `.gitignore` | Extension patterns were lowercase-only (ineffective on case-sensitive filesystems for `.SFC`, `.SRM`, etc.), protected/build directories used leading `/` anchors (missing nested paths), and common ROM/patch/state/archive/media/secret patterns were missing. | Fixed | `c95bf81` | `test_repo_security.py::test_gitignore_case_sensitivity_and_nested_dirs` |
| `BUG-012` | High | Repository | No versioned, reproducible pre-commit guard existed to block force-staged (`git add -f`), renamed, binary, oversized, or known-hash proprietary files, or CRLF hooks. | Fixed | `c95bf81` | `test_repo_security.py` (9/9) |
| `BUG-013` | Medium | Repository | No `.gitattributes` enforced LF line endings (risking CRLF breakage in shell hooks under Windows `core.autocrlf=true`). | Fixed | `c95bf81` | `test_repo_security.py::test_pre_commit_hook_uses_lf_line_endings` |
| `BUG-014` | Medium | `tests/test_repo_security.py` | `_init_temp_repo` wrote `.githooks/pre-commit` with `write_bytes` without `chmod(0o755)` (and omitted copying `tools/install_hooks.py`), so POSIX Git runners (Linux/macOS CI) would ignore the non-executable synthetic hook. | Fixed | Pending (Block 4) | `test_repo_security.py` (local Windows + `check_staged.py --tracked` `100755` check; POSIX CI pending push) |
