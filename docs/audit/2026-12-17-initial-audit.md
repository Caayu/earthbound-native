# Initial Repository Audit — 2026-12-17

- **Date:** 2026-12-17
- **Milestone:** `v0.1.0-A` (continuation of the 2026-12-17 audit)
- **Scope:** Root workspace, `.git/config`, `.gitignore`, `tools/verify_rom.py`, top-level metadata of local `candidates/` clones, and host tooling availability.
- **Out of scope:** Incorporating candidate code, extracting ROM assets, implementing a renderer, or pushing to remote `origin`.

## 1. Baseline State (Before `v0.1.0-A` Changes)

- Branch `main` initialized with **no commits yet**; `remote.origin.url` configured to `https://github.com/Caayu/earthbound-native.git`.
- Tracked files: none. Untracked visible files: `.gitignore` (100 lines), `tools/verify_rom.py` (211 lines).
- Git-ignored local items:
  - `EarthBound (USA).sfc` (3,145,728 bytes) — user-owned original ROM, verified read-only to match expected No-Intro SHA-256 `a8fe2226728002786d68c27ddddf0b90a894db52e4dfe268fdf72a68cae5f02e` (unheadered, SNES checksum `0x4048`, valid).
  - `candidates/` — 5 external repository clones (see [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) for remotes, commits, and observed root licenses).
- `core.hooksPath` was unset; only sample hooks existed in `.git/hooks/`.
- No `.gitattributes`, no automated tests, no `LICENSE`, and no agent/governance documentation existed.
- Host environment: Windows (PowerShell 5.1), Git `2.52.0.windows.1` (global `core.autocrlf=true`, local `core.ignorecase=true`), Python `3.15.2` (no `pytest` installed; `python3`, `python`, and `py -3` available inside Git's `/bin/sh`).

## 2. Key Findings & Remediation

All 13 code/configuration defects identified during inspection are tracked in
[BUG_REGISTRY.md](../BUG_REGISTRY.md):

- **Repository security (`BUG-011`–`BUG-013`, remediated in `c95bf81`):**
  Hardened `.gitignore` with case-insensitive character classes and unanchored
  nested-directory rules (`**/...` for multi-segment paths), added
  `.gitattributes` for LF normalization, and added the versioned fail-closed
  pre-commit guard (`.githooks/pre-commit`, `tools/check_staged.py`,
  `tools/install_hooks.py`) plus synthetic tests (`tests/test_repo_security.py`).
  See [ADR-0001](../decisions/ADR-0001-repository-security-and-pre-commit.md).
- **ROM verifier (`BUG-001`–`BUG-010`, remediated in `2a4e8f7`):**
  Fixed `native_irq` vector offset (`0xFFEC` -> `0xFFEE`, resolving `0x0000` ->
  `0x814B` on the local ROM), renamed `rom_Boundary_kb` -> `rom_size_kb`,
  bounded size-code bit shifts, gated extended-header parsing on
  `developer_id == 0x33`, generalized SNES checksum mirroring, fixed 512-byte
  copier header detection for arbitrary bank-aligned ROM sizes, unified the
  18-key JSON schema and exit codes `0`–`5`, removed hardcoded `-USA` text
  output, and hardened `--emit-normalized` (refuses unverified ROMs, existing
  files without `--force`, source overwrite, directories, non-gitignored repo
  paths, and `.git/`; writes atomically from verified bytes without creating
  stray parent directories). Added `tests/test_verify_rom.py`.
- **Governance & graphics scope (remediated in `v0.1.0-A` Block 3):**
  Added `AGENTS.md`, `GEMINI.md`, `THIRD_PARTY_NOTICES.md`, `docs/STATUS.md`,
  `docs/NEXT_TASKS.md`, `docs/ROADMAP.md`, `docs/BUG_REGISTRY.md`,
  `docs/decisions/` (including [ADR-0002](../decisions/ADR-0002-initial-graphics-direction.md)),
  and `docs/testing/`.

## 3. Open Licensing & Governance Risks (Deferred to `v0.1.0-B`)

1. **No repository `LICENSE` yet:** Needs user decision before publishing or accepting external contributions.
2. **Candidate licensing constraints:** Three local clones (`BrianPugh-earthbound`, `EarthBoundRecomp`, `Herringway-ebsrc`) have no root `LICENSE` file; `snesrecomp` uses PolyForm Noncommercial 1.0.0; `Phase-Distorter` is MIT at root while its `NOTICE.md` records upstream disassembly provenance from `Herringway/ebsrc` (no top-level license) plus mixed LGPL/MIT/zlib/GPL+exception runtimes. All five remain strictly unbundled and git-ignored.
3. **Hook opt-in on fresh clones:** Because Git does not auto-apply `core.hooksPath`, server-side CI verification should be evaluated in `v0.1.0-B` prior to collaborative work.
4. **Remote push pending:** Local commits remain on `main` only until the user authorizes pushing to `origin`.
