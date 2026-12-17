# Testing & Verification

## Principles

- **Stdlib only:** Automated tests use Python's built-in `unittest` so they run
  with zero external dependencies (Python 3.10+).
- **Synthetic fixtures only:** Tests generate all binary fixtures dynamically in
  isolated `tempfile.TemporaryDirectory()` folders. Automated suites never read,
  modify, or store the original ROM or proprietary assets.
- **Future graphics tests:** Must use original or properly licensed content
  (see [ADR-0002](../decisions/ADR-0002-initial-graphics-direction.md)).
- **Evidence required:** Do not report a check as passing without executing it
  after the latest edit and recording command, exit code, and result summary in
  a milestone evidence file (`docs/testing/evidence-<milestone>.md`).

## Standard Commands

```powershell
# Verify local Git hook is active
python tools/install_hooks.py --check

# Run full automated test suite (synthetic fixtures only)
python -m unittest discover -s tests -v

# Run staged security guard manually in JSON mode
python tools/check_staged.py --staged --json

# Optional manual read-only check of a user-supplied local ROM
python tools/verify_rom.py
python tools/verify_rom.py --json
```

## Exit Code Contracts

### `tools/verify_rom.py`

| Code | Constant | Meaning |
| --- | --- | --- |
| `0` | `EXIT_OK` | Matches expected EarthBound (USA) headerless image (and `--emit-normalized`, if given, succeeded). |
| `1` | `EXIT_MISMATCH` | Parsed cleanly, but size or hash does not match expected EarthBound (USA) image (no copy emitted). |
| `2` | `EXIT_USAGE` | Invalid CLI arguments (`argparse`). |
| `3` | `EXIT_INPUT_ERROR` | Missing path, not a regular file, exceeds `MAX_ROM_SIZE_BYTES`, or read/stat error. |
| `4` | `EXIT_INVALID_FORMAT` | Too small to contain a SNES HiROM header (`< 65,536` bytes after stripping any 512-byte copier header). |
| `5` | `EXIT_OUTPUT_ERROR` | `--emit-normalized` refused or failed (same file as source, directory, exists without `--force`, not git-ignored inside a Git repo, inside `.git/`, or write error). |

With `--json`, stdout always contains a single valid JSON object with
`schema_version: 1` and the same 18 top-level keys across `ok`, `mismatch`, and
`error` outcomes.

### `tools/check_staged.py`

| Code | Constant | Meaning |
| --- | --- | --- |
| `0` | `EXIT_OK` | All inspected entries passed. |
| `1` | `EXIT_VIOLATION` | One or more policy violations detected; commit blocked. |
| `2` | `EXIT_ERROR` | Usage error or Git/I/O failure (fail-closed). |

## Test Suites

- [tests/test_repo_security.py](../../tests/test_repo_security.py) — `.gitignore` case sensitivity and nested dirs, `install_hooks.py`, end-to-end `.githooks/pre-commit` execution on synthetic staged files (extensions, dirs, save states, secrets, oversized blobs, NUL binaries, magic bytes, SNES LoROM/HiROM headers, raw/headered/streaming SHA-256, CRLF hooks, symlinks, submodules, staged-blob vs. working-tree isolation, deletions, `--json`, `--files`).
- [tests/test_verify_rom.py](../../tests/test_verify_rom.py) — Header parsing, `0xFFEE` native IRQ vector, `rom_size_kb` key, bounds safety, extended-header gating (`0x33`), checksum mirroring (power-of-two and non-power-of-two), bank-aligned copier header detection, non-USA output, JSON schema consistency, exit codes `0`–`5`, and `--emit-normalized` safety rules.
