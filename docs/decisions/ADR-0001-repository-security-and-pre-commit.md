# ADR-0001: Repository Security & Pre-Commit Guard

- **Status:** Accepted
- **Date:** 2026-12-17
- **Milestone:** `v0.1.0-A`

## Context

The local workspace holds an original user-owned SNES ROM (`EarthBound (USA).sfc`)
and five external reference clones under `candidates/`. On 2026-12-17, the initial
`.gitignore` used lowercase-only extensions and leading-slash anchored directory
rules (leaving mixed-case names and nested paths exposed on case-sensitive
filesystems), and no versioned pre-commit check prevented `git add -f`, renamed
ROMs, binary dumps, secrets, or CRLF-corrupted shell hooks from being committed.
Git also does not version `.git/hooks/`, and the host runs Windows with global
`core.autocrlf=true` and Python 3.15 without third-party packages installed.

## Decision

1. **Cross-platform `.gitignore`:** Use case-insensitive character-class patterns
   (e.g., `*.[sS][fF][cC]`) and unanchored directory rules (plus `**/...` for
   multi-segment paths such as `**/[pP][oO][cC]/[rR][uU][nN]/`) covering ROMs,
   patches, saves, numbered save states, debug dumps, extracted SNES/EarthBound
   assets, archives, generic binaries, media files, build artifacts, secrets, and
   IDE/OS metadata.
2. **LF normalization:** Commit `.gitattributes` enforcing `* text=auto eol=lf`
   and explicit LF on `.githooks/*`, `*.sh`, `*.py`, `*.md`, `*.json`, and
   dotfiles so hooks run reliably under Git for Windows `/bin/sh`, macOS, and Linux.
3. **Versioned fail-closed hook:** Store `.githooks/pre-commit` (mode `100755`,
   LF) and activate it via `python tools/install_hooks.py` (`git config --local
   core.hooksPath .githooks`). The hook probes `python3`, `python`, and `py -3`
   for Python 3.10+ and **blocks the commit** if no interpreter is found.
4. **Staged-blob inspection (`tools/check_staged.py`):** Implement in Python
   stdlib only. Inspect Git index blobs (not working-tree files) and block:
   - Forbidden extensions, filenames (e.g., `.state*`, `.env`), and directory segments.
   - Paths matched by `.gitignore` under `core.ignorecase=false` (`git add -f`).
   - Symlinks (`120000`) and unapproved submodules/gitlinks (`160000`).
   - Blobs exceeding 256 KiB (checked via `git cat-file -s` before reading).
   - Known proprietary ROM SHA-256 hashes (raw and after a 512-byte copier header,
     including streaming checks up to 16 MiB + 512 B for oversized files).
   - Known binary/patch/archive/media magic bytes, valid LoROM/HiROM SNES internal
     headers (with or without 512-byte copier header), and unexpected NUL bytes.
   - CR bytes (`\r`) inside `.githooks/*` or `*.sh` blobs.
5. **Allowlist exception process:** `ALLOWLISTED_BINARY_PATHS` starts empty. Any
   future tracked binary fixture (such as an original/licensed graphics test
   image) requires explicit `.gitignore` negation, an allowlist entry, license
   provenance in [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md), and an ADR.

## Consequences

- Zero external dependencies are required to run hooks or security tests.
- Fresh clones must run `python tools/install_hooks.py` once (Git does not
  auto-enable `core.hooksPath` for security reasons). Adding a CI check that runs
  the same guard on pull requests is deferred to `v0.1.0-B`.
- Legitimate future media/binary assets cannot be added silently; they require
  deliberate review.
