# Third-Party Notices & Provenance

> **Last verified:** 2026-12-17 (`v0.1.0-B`)

## 1. Tracked Repository Contents

- **Repository license scope:** [LICENSE](LICENSE) (`MIT`, `Copyright (c) 2026
  Caayu`) applies **exclusively** to original code, scripts, and documentation
  authored for `earthbound-native`. It does **not** relicense any third-party
  software, upstream disassembly, or proprietary game material (see
  [ADR-0004](docs/decisions/ADR-0004-repository-license.md)).
- **Third-party source code incorporated:** None.
- **Third-party binaries or assets incorporated:** None.
- **Third-party Python/package dependencies:** None (all scripts and tests under
  `tools/` and `tests/` use only the Python 3.10+ standard library).
- **Third-party native C++ dependencies:** None in `v0.1.0-B` (no native C++
  source or build files exist yet).
- **Proprietary game data:** None. This repository does **not** include,
  distribute, extract, or link to any ROM image, patch, save file, screenshot,
  or extracted asset from *EarthBound* or *Mother 2*. Those names are used
  strictly to identify a user-supplied local ROM for integrity verification.
  This is an independent project with no affiliation with Nintendo, APE Inc.,
  Shigesato Itoi, or HAL Laboratory.

## 2. Local Unbundled Reference Clones (`candidates/` — Git-Ignored)

The following external repositories exist **only** as local, git-ignored clones
under `candidates/` inspected read-only during `v0.1.0-B`. **Zero code, data,
screenshots, binaries, or submodules from these directories have been copied
into or linked by this repository.** For full provenance, transitive
dependencies, submodule hashes, and required permissions, see
[docs/audit/2026-12-17-candidate-audit.md](docs/audit/2026-12-17-candidate-audit.md).

| Local Directory | Upstream Remote | Observed `HEAD` | Root License Observed | Key Constraint / Status |
| --- | --- | --- | --- | --- |
| `candidates/BrianPugh-earthbound` | `https://github.com/BrianPugh/earthbound.git` | `228e9391` (2026-11-10) | None (all rights reserved) | README says "open-source" without a license; 1 uninitialized submodule (`tamp`); **do not incorporate** |
| `candidates/EarthBoundRecomp` | `https://github.com/nickclyde/EarthBoundRecomp.git` | `fe1155dc` (2026-07-31) | None (all rights reserved) | 1 uninitialized submodule (`snesrecomp`); commits 5 game screenshots; **do not incorporate** |
| `candidates/Herringway-ebsrc` | `https://github.com/Herringway/ebsrc.git` | `89535178` (2026-12-09) | None (all rights reserved) | Full 65816 disassembly; no license grant; **do not incorporate** |
| `candidates/Phase-Distorter` | `https://github.com/TheRunaway5/Phase-Distorter.git` | `d6b5802b` (2026-10-19) | `MIT` *(root only)* | `NOTICE.md` records `generated/` derives from unlicensed `Herringway/ebsrc` (`0197d6c1`); bundles `spc_dsp` (`LGPL-2.1-or-later`), `imgui` (`MIT`), `sdl2` (`zlib`), `crt-lottes-fast` (`Unlicense`), GCC runtimes (`GPL-3.0` + exception), prebuilt binaries, ZIPs, and 6 game screenshots; **do not incorporate** |
| `candidates/snesrecomp` | `https://github.com/RetroPortingToolKit/snesrecomp.git` | `5307c635` (2026-12-10) | `PolyForm-Noncommercial-1.0.0` + `PERMISSIONS.md` | Non-OSI, noncommercial; 6 uninitialized submodules; duplicated/conflicting `S-DD1` attribution text; rejects MSVC on Windows; **do not incorporate** |

## 3. Adding a Dependency Later

Before incorporating any third-party library, snippet, or original/licensed
binary fixture (from its canonical upstream, never from unapproved `candidates/`):

1. Verify the exact SPDX license, provenance, and transitive obligations
   (including binary notice propagation and copyleft relinking rules).
2. Confirm compatibility with `MIT` (or record a separate licensing decision).
3. Record the component's name, pinned version/commit, upstream URL, license
   text/notice, and scope in this file.
4. Record an ADR under `docs/decisions/` approving its inclusion (and updating
   `.gitignore` + `ALLOWLISTED_BINARY_PATHS` if it is a binary fixture, per
   [ADR-0001](docs/decisions/ADR-0001-repository-security-and-pre-commit.md)).
