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
| `BUG-014` | Medium | `tests/test_repo_security.py` | `_init_temp_repo` wrote `.githooks/pre-commit` with `write_bytes` without `chmod(0o755)` (and omitted copying `tools/install_hooks.py`), so POSIX Git runners (Linux/macOS CI) would ignore the non-executable synthetic hook. | Fixed | `d770245` | `test_repo_security.py` (10/10 local Windows + `check_staged.py --tracked` `100755` check; POSIX CI pending push) |
| [BUG-015](#bug-015) | Medium | Frame pacing | Exclusive 4K at 75 Hz with VSync 1 presents faster than expected on the tested Windows host. | Open | — | [v0.1.0-D evidence](testing/evidence-v0.1.0-D.md) |
| [BUG-016](#bug-016) | High | SNES audio boot | A 16-bit port write could stall startup with the display disabled. | Fixed | See [evidence](testing/evidence-v0.3.0.md#paired-port-regression) | `SPC upload and execution signal the main CPU through port 2` |

## BUG-016

A single 65C816 word store to `$2140` can synchronize the APU between
the low and high byte writes. The upload handler immediately echoed the
low byte and read stale data from port 1. The SPC program failed to signal
the CPU, which kept the display blank. Sampling the other ports two SPC
cycles later restores the startup handshake. The regression test exercises
both separate writes and paired writes with original code.

## BUG-015

**Uneven frame pacing at 75 Hz.** On Windows x64, Release, SDL3 3.4.16
(`direct3d11`), the native 3840×2160 desktop ran at 120 Hz with 200% scaling.
In exclusive fullscreen at 3840×2160, Calibration, square pixels and HUD on,
SDL reported the requested 75 Hz and VSync interval 1. One refresh should take
13.33 ms. The application recorded a median near 10 ms and 91–94 FPS.

| Build | Warmup / measured frames | FPS | P50 (ms) | P95 (ms) | P99 (ms) |
| --- | --- | --- | --- | --- | --- |
| `0.1.0-d` | 30 / 180 | 92.79 | 10.02 | 13.40 | 13.49 |
| `0.1.0-d` | 60 / 150 | 91.46 | 10.02 | 13.38 | 13.45 |
| `0.1.0` | 30 / 180 | 93.74 | 10.03 | 13.39 | 13.52 |
| `0.1.0` | 60 / 150 | 92.02 | 10.05 | 13.51 | 13.60 |
| `0.2.0` | 30 / 180 | 92.46 | 10.04 | 13.41 | 13.59 |
| `0.2.0` | 60 / 150 | 92.40 | 10.03 | 13.40 | 13.52 |

To reproduce on a display offering this mode, build the [Windows demo](../README.md)
and run from the repository root. Use 30 or 60 warmup frames and keep the
total at 210. Check the reported mode and VSync in each JSON before comparing.

```powershell
New-Item -ItemType Directory -Force local/benchmarks/v0.2.0 | Out-Null
.\dist\v0.2.0-win64\earthbound-native.exe --mode fullscreen --width 3840 --height 2160 --refresh-hz 75 --vsync-interval 1 --scene calibration --aspect square --hud --warmup-frames 60 --max-frames 210 --benchmark-json local/benchmarks/v0.2.0/fs-4k-75hz-vs1-w60.json
```

At 4K, 60, 100 and 120 Hz tracked their respective targets on this host.
Use one of these modes where available. No interval exceeded the 20 ms spike
threshold at 75 Hz, so the spike counter alone misses this symptom. The cause
and physical panel scanout remain unverified. To close this issue, repeat both
runs under the same conditions and verify pacing near 13.33 ms and 75 FPS.
