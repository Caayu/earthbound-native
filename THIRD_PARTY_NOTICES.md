# Third-Party Notices & Provenance

> **Last verified:** 2026-12-17 (`v0.1.0-A`)

## 1. Tracked Repository Contents

- **Third-party source code incorporated:** None.
- **Third-party binaries or assets incorporated:** None.
- **Third-party Python/package dependencies:** None (all tools and tests under
  `tools/` and `tests/` use only the Python standard library).
- **Proprietary game data:** None. This repository does **not** include,
  distribute, or link to any ROM image or extracted asset from *EarthBound* or
  *Mother 2*. Those names are used strictly to identify the user's own local ROM
  for integrity verification. No affiliation with Nintendo, APE Inc., or HAL
  Laboratory is claimed or implied.

## 2. Local Unbundled Reference Clones (`candidates/` — Git-Ignored)

The following external repositories exist **only** as local, git-ignored clones
under `candidates/` for future architecture and licensing evaluation (planned
for `v0.1.0-B`). **Zero code, data, or assets from these directories have been
copied into or linked by this repository.**

| Local Directory | Upstream Remote | Observed `HEAD` | Root License Observed | Status |
| --- | --- | --- | --- | --- |
| `candidates/BrianPugh-earthbound` | `https://github.com/BrianPugh/earthbound.git` | `228e9391` (2026-11-10) | None at repository root | Reference only; **do not incorporate** |
| `candidates/EarthBoundRecomp` | `https://github.com/nickclyde/EarthBoundRecomp.git` | `fe1155d` (2026-07-31) | None at repository root | Reference only; **do not incorporate** |
| `candidates/Herringway-ebsrc` | `https://github.com/Herringway/ebsrc.git` | `8953517` (2026-12-09) | None at repository root | Reference only; **do not incorporate** |
| `candidates/Phase-Distorter` | `https://github.com/TheRunaway5/Phase-Distorter.git` | `d6b5802` (2026-10-19) | MIT (`LICENSE`); `NOTICE.md` states CPU translation derives from `Herringway/ebsrc` (no top-level license) and bundles LGPL-2.1-or-later (`spc_dsp`), MIT (Dear ImGui), zlib (SDL2), and GPL+exception Linux GCC runtimes | Reference only; **do not incorporate** without full provenance review |
| `candidates/snesrecomp` | `https://github.com/RetroPortingToolKit/snesrecomp.git` | `5307c63` (2026-12-10) | PolyForm Noncommercial License 1.0.0 (`LICENSE`) | Reference only; **do not incorporate** without license compatibility decision |

## 3. Adding a Dependency Later

Before incorporating any third-party library, snippet, or licensed asset:

1. Verify the exact SPDX license, provenance, and transitive obligations.
2. Add the component's name, version/commit, URL, license text/notice, and scope to this file.
3. Record an ADR under `docs/decisions/` approving its inclusion.
