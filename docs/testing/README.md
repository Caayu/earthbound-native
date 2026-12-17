# Testing & Verification

## Principles

- **Stdlib only:** Automated tests and validators use Python's built-in standard
  library (`unittest`, Python 3.10+) so they run with zero external dependencies.
- **Synthetic fixtures only:** Tests generate all binary fixtures dynamically in
  isolated `tempfile.TemporaryDirectory()` folders. Automated suites never read,
  modify, or store the original ROM or proprietary assets.
- **Future graphics tests:** Must use original or properly licensed content
  (see [ADR-0002](../decisions/ADR-0002-initial-graphics-direction.md) and
  [ADR-0003](../decisions/ADR-0003-technical-foundation-and-cpp-architecture.md)).
- **Evidence required:** Do not report a check as passing without executing it
  after the latest edit and recording command, exit code, and result summary in
  a milestone evidence file (`docs/testing/evidence-<milestone>.md`).

## Standard Commands

These same commands run in GitHub Actions (`.github/workflows/ci.yml`):

```powershell
# Verify local Git hook is active
python tools/install_hooks.py --check

# Verify all tracked Git index blobs (hooks, modes, LF, .gitignore, binaries, ROM hashes)
python tools/check_staged.py --tracked --repo-root .

# Run staged security guard manually in JSON mode
python tools/check_staged.py --staged --json

# Validate internal Markdown links and heading anchors across tracked docs
python tools/check_docs_links.py --repo-root .

# Verify multi-agent skill adapters and metadata/entrypoint/config consistency
python tools/sync_agent_skills.py --repo-root . --check
python tools/check_skills.py --repo-root .

# Run full automated Python test suite (synthetic fixtures only)
python -m unittest discover -s tests -v

# Configure, build, and test native C++20 targets (Windows x64)
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Debug -WarningsAsErrors -Test
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Release -WarningsAsErrors -Test -Stage -StageDir dist/v0.3.0-win64
./dist/v0.3.0-win64/earthbound-native.exe --benchmark-native
python tests/snes_player.py dist/v0.3.0-win64/earthbound-native.exe 180

# Run reproducible 1080p-8K Classic fidelity checks & live frametime benchmarks (outputs in local/)
python tools/run_render_validation.py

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

### `tools/check_staged.py` (`--staged`, `--tracked`, `--files`)

| Code | Constant | Meaning |
| --- | --- | --- |
| `0` | `EXIT_OK` | All inspected entries passed. |
| `1` | `EXIT_VIOLATION` | One or more policy violations detected (or missing required protection file / non-executable hook in index). |
| `2` | `EXIT_ERROR` | Usage error or Git/I/O failure (fail-closed). |

### `tools/check_docs_links.py`

| Code | Constant | Meaning |
| --- | --- | --- |
| `0` | `EXIT_OK` | All internal relative links and heading anchors resolved inside the repository. |
| `1` | `EXIT_BROKEN` | One or more broken links, missing anchors, repo escapes, or `file://` URIs found. |
| `2` | `EXIT_ERROR` | Usage error or Git/I/O failure (fail-closed). |

### `tools/check_skills.py`

| Code | Constant | Meaning |
| --- | --- | --- |
| `0` | `EXIT_OK` | All workspace skills under `.agents/skills/` are valid and indexed in `GEMINI.md`. |
| `1` | `EXIT_INVALID` | One or more skill layout, frontmatter, encoding, section, size, or index-sync errors found. |
| `2` | `EXIT_ERROR` | Usage error or runtime failure. |

## Test Suites

- [SNES tests](../../tests/cpp/test_snes.cpp) execute synthetic cartridges
  in memory. The [Ribbons player smoke test](../../tests/snes_player.py) runs
  original NTSC and PAL homebrew in a temporary directory. CTest uses dummy
  video and audio drivers. See [v0.3.0 evidence](evidence-v0.3.0.md).

- [Translator tests](../../tests/test_translate.py) check little-endian operands,
  relative targets and invalid programs. [Native tests](../../tests/cpp/test_cpu.cpp)
  compare generated functions with expected CPU and RAM states. CTest also
  runs the SDL dummy-driver demo and checksum benchmark. See
  [v0.2.0 evidence](evidence-v0.2.0.md).

- [tests/test_repo_security.py](../../tests/test_repo_security.py) — `.gitignore` case sensitivity and nested dirs, `install_hooks.py`, end-to-end `.githooks/pre-commit` execution on synthetic staged files (extensions, dirs, save states, secrets, oversized blobs, NUL binaries, magic bytes, SNES LoROM/HiROM headers, raw/headered/streaming SHA-256, CRLF line endings, symlinks, submodules, staged-blob vs. working-tree isolation, deletions, `--json`, `--files`, and `--tracked` mode including hook `100755` enforcement and required protection files).
- [tests/test_verify_rom.py](../../tests/test_verify_rom.py) — Header parsing, `0xFFEE` native IRQ vector, `rom_size_kb` key, bounds safety, extended-header gating (`0x33`), checksum mirroring (power-of-two and non-power-of-two), bank-aligned copier header detection, non-USA output, JSON schema consistency, exit codes `0`–`5`, and `--emit-normalized` safety rules.
- [tests/test_check_docs_links.py](../../tests/test_check_docs_links.py) — Relative link resolution, GitHub-style heading anchors (including duplicates and code spans), fenced/inline code exclusions, missing targets/anchors, repo escapes, `file://` URI rejection, and CLI exit codes.
- [tests/test_check_skills.py](../../tests/test_check_skills.py) — Valid skill discovery, stray-file detection, CRLF/frontmatter/name/section/description checks, `GEMINI.md` index synchronization, and CLI validation against `.agents/skills/`.
