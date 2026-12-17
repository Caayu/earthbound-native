# Third-Party Notices & Provenance

> **Last verified:** 2026-12-17 (`v0.3.0`)

## 1. Tracked Repository Contents

- **Repository license scope:** [LICENSE](LICENSE) (`MIT`, `Copyright (c) 2026
  Caayu`) applies **exclusively** to original code, scripts, and documentation
  authored for `earthbound-native`. It does **not** relicense any third-party
  software, upstream disassembly, or proprietary game material (see
  [ADR-0004](docs/decisions/ADR-0004-repository-license.md)).
- **Third-party source code incorporated (vendored/copied):** None.
- **Third-party binaries or assets incorporated:** None.
- **Third-party Python/package dependencies:** None (all scripts and tests under
  `tools/` and `tests/` use only the Python 3.10+ standard library).
- **External native dependencies:** LakeSnes (filtered C sources), SDL3,
  Catch2 (tests only) and two vcpkg build helpers. See Section 2 below and
  [ADR-0005](docs/decisions/ADR-0005-native-dependencies-and-vcpkg-baseline.md).
- **Proprietary game data:** None. This repository does **not** include,
  distribute, extract, or link to any ROM image, patch, save file, screenshot,
  or extracted asset from *EarthBound* or *Mother 2*. Those names are used
  strictly to identify a user-supplied local ROM for integrity verification.
  This is an independent project with no affiliation with Nintendo, APE Inc.,
  Shigesato Itoi, or HAL Laboratory.

## 2. Approved External Native Dependencies (Not Vendored)

LakeSnes is resolved separately under [ADR-0008](docs/decisions/ADR-0008-snes-runtime.md).
The remaining packages use the pinned `vcpkg` Git registry baseline
`6ade29bbd5a4c7e99439ec52adbc63c073953a57` (`2026-09-24T19:59:34Z`) or matching
system CMake packages. Zero source files or binaries from these libraries are
tracked in Git; local build/staging outputs remain git-ignored.

| Component | Scope | Pinned Version | Upstream URL & Tag / Commit | SPDX License | Redistribution Notice |
| --- | --- | --- | --- | --- | --- |
| LakeSnes | SNES interpreter and hardware emulation, excluding boot bytes and front end | 2023-12-02 | [angelo-wf/LakeSnes](https://github.com/angelo-wf/LakeSnes/tree/9db90b86e46a377609305e298dd92d71cd1d4c8a) | MIT | Copyright (c) 2021-2023 angelo_wf and contributors. Include full [LICENSE.txt](https://github.com/angelo-wf/LakeSnes/blob/9db90b86e46a377609305e298dd92d71cd1d4c8a/LICENSE.txt) as `licenses/lakesnes.txt`. See [audit](docs/audit/2026-12-17-snes-cores.md). |
| **SDL3** (`sdl3`) | Runtime (window, events, input, `SDL_Renderer`) | `3.4.16` (port `#1`) | `https://github.com/libsdl-org/SDL` (`release-3.4.16`, `fa2c02bb6e21974a89ea9824bc53c9932abe5f9c`) | `Zlib AND MIT AND Apache-2.0 AND BSD-3-Clause` | Core SDL3: `Copyright (C) 1997-2026 Sam Lantinga` (`Zlib`). Staged binaries bundle `share/sdl3/copyright` covering bundled `hidapi`, `stb_image.h`, `yuv2rgb`, and `SDL_opengles2_gl2*.h` notices. Linux enables only `x11` and `wayland` (`ibus`/`dbus` excluded). |
| **Catch2** (`catch2`) | Test-only (`tests/cpp/`, not shipped in runtime binary) | `3.16.0` (port `#0`) | `https://github.com/catchorg/Catch2` (`v3.16.0`, `317ac1ed4c0bb6e6b91eafc817e05c488feffcb3`) | `BSL-1.0` | Boost Software License 1.0 (not redistributed with runtime executable). |
| `vcpkg-cmake` | Build-time host helper only | `2025-08-07` | `https://github.com/microsoft/vcpkg` (tree `16b9390dfeaca6df7288ba3f827e40e48e5fc942`) | `MIT` | Not linked or redistributed. |
| `vcpkg-cmake-config` | Build-time host helper only | `2026-07-21` | `https://github.com/microsoft/vcpkg` (tree `51befcb03097f8d19c1c59f9ec3625e69d85322a`) | `MIT` | Not linked or redistributed. |

## 3. Local Unbundled Reference Clones (`candidates/` — Git-Ignored)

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

## 4. Adding a Dependency Later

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
