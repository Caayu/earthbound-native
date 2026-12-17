# ADR-0005: Native Dependencies, Graphics Backend & vcpkg Baseline

- **Status:** Accepted
- **Date:** 2026-12-17
- **Milestone:** `v0.1.0-C`

## Context

[ADR-0002](ADR-0002-initial-graphics-direction.md) defines the classic pixel-art
presentation requirements (exact integer scaling, nearest-neighbor sampling,
optional aspect-ratio correction, 4K output, and consistent frame pacing), and
[ADR-0003](ADR-0003-technical-foundation-and-cpp-architecture.md) specifies ISO
C++20, CMake 3.22+, Ninja, `find_package(<Pkg> CONFIG REQUIRED)`, opt-in `vcpkg`
manifest mode, and shortlisted `SDL3` + `Catch2 v3`. Before introducing
`vcpkg.json`, `CMakeLists.txt`, or native build targets in `v0.1.0-C`, every
third-party dependency must be pinned to an exact version, audited for SPDX
license compatibility and transitive obligations, and recorded in
[THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md).

## Decision

### 1. Pinned `vcpkg` Registry Baseline

Manifest mode uses `vcpkg.json` plus `vcpkg-configuration.json` with a pinned
Git default registry (compatible with both standalone `vcpkg` clones and Visual
Studio's read-only bundled `vcpkg`):

- **Registry:** `https://github.com/microsoft/vcpkg` (`kind: "git"`)
- **Baseline SHA:** `6ade29bbd5a4c7e99439ec52adbc63c073953a57`
- **Baseline commit date:** `2026-09-24T19:59:34Z`
- **Rationale:** Provides current stable `SDL3` and `Catch2 v3` releases, avoids
  unpinned `FetchContent` or Git submodules (`160000` remains blocked), and
  matches the embedded baseline shipped with the host Visual Studio 18 bundled
  `vcpkg` (`2026-09-26-51bf87ca6e9bf3e622d84ff323bd202ab1ca0c0b`).
- `CMakeLists.txt` still resolves packages exclusively through
  `find_package(SDL3 CONFIG REQUIRED)` and
  `find_package(Catch2 3 CONFIG REQUIRED)` so system-installed packages (Linux
  distros, Homebrew) and offline caches remain supported via non-vcpkg presets.

### 2. Approved & Pinned Native Dependencies

No third-party source code is vendored or copied into this repository; only
manifest metadata is tracked. All runtime and test licenses below are permissive
and compatible with the repository's `MIT` license
([ADR-0004](ADR-0004-repository-license.md)).

| Package | Role | Version (port) | Upstream Tag / Commit | vcpkg Port Git Tree | SPDX License |
| --- | --- | --- | --- | --- | --- |
| `SDL3` (`sdl3`) | Windowing, events, input, HiDPI, 2D renderer | `3.4.16` (`#1`) | `release-3.4.16` / `fa2c02bb6e21974a89ea9824bc53c9932abe5f9c` (2026-09-02) | `6bdd4c7007d6ef38cfd0de4a6a4c21556cbb3ac5` | `Zlib AND MIT AND Apache-2.0 AND BSD-3-Clause` |
| `Catch2` (`catch2`) | Unit-test framework (test targets only) | `3.16.0` (`#0`) | `v3.16.0` / `317ac1ed4c0bb6e6b91eafc817e05c488feffcb3` (2026-08-25; tag obj `fd79eadb5bc1760e7cbae12fd45b0d0040d1bb73`) | `4394ab9e0013ef0da5c5867419119a7b8b6b5f06` | `BSL-1.0` |
| `vcpkg-cmake` | Host CMake helper (build-time only) | `2025-08-07` | `microsoft/vcpkg` port | `16b9390dfeaca6df7288ba3f827e40e48e5fc942` | `MIT` |
| `vcpkg-cmake-config` | Host CMake helper (build-time only) | `2026-07-21` | `microsoft/vcpkg` port | `51befcb03097f8d19c1c59f9ec3625e69d85322a` | `MIT` |

Upstream source archive SHA-512 checksums verified in the pinned portfiles:

- `libsdl-org/SDL` `release-3.4.16`:
  `d815b28f72d60e4d83e31d878bcf2dd52089353637a4ffd0fd094deaafaaa5b5ee797caad9eeb952f6c28a2bbe26253092c294ce1aefbeb92d85469f35229ed1`
- `catchorg/Catch2` `v3.16.0`:
  `b17a1d03bd206ec2a006bfd2cb6a40cb641dd6c3ee192f4e4830ecc2c7fe60ffb2d98397adbb7c039b065c891ebc5dcd0e02331dff472ced7411f8263e1d7b29`

### 3. Transitive Dependency Reduction (`SDL3` Features)

In `vcpkg`, `sdl3`'s default feature set on Linux includes `ibus`, which in turn
depends on `dbus` (adding `AFL-2.1 OR GPL-2.0-or-later` obligations and extra
build dependencies). Therefore, `vcpkg.json` sets `"default-features": false` on
`sdl3` and explicitly enables only `x11` and `wayland` with
`"platform": "linux"`. On Windows and macOS, SDL3 links strictly against native
OS frameworks/libraries with zero extra `vcpkg` runtime ports.

### 4. Initial Graphics & Presentation API (`SDL_Renderer`)

- Adopt **`SDL_Renderer`** (inside `src/platform/` only, strictly hidden behind
  private headers) for `v0.1.0-C`:
  - Experimental `256x224` streaming texture in native-endian 32-bit
    `SDL_PIXELFORMAT_ARGB8888` (`0xAARRGGBB`, matching `uint32_t` pixels in
    `src/presentation/`).
  - Explicit `SDL_SCALEMODE_NEAREST` on all presented textures.
  - Explicit integer destination rectangles computed by `src/presentation/`
    against physical drawable pixel dimensions (`SDL_GetWindowSizeInPixels`).
  - Clear letterbox/pillarbox margins before presenting; no generative filters
    or mandatory post-processing effects.
- `SDL_GPU` remains an available upgrade path within the same dependency if
  explicit swapchain or shader control is ever required by a future ADR.
- `Catch2` is linked **only** into test executables under `tests/cpp/` and is
  gated behind `BUILD_TESTING` (default `ON`).

### 5. Binary Redistribution Notice Obligation

When staging a local or release binary package containing `SDL3.dll` (or a
statically linked `SDL3` binary), the staging script must bundle:

- Repository `LICENSE` (`MIT`, original works only).
- `THIRD_PARTY_NOTICES.md`.
- The upstream `SDL3` copyright/notice bundle (`share/sdl3/copyright` from
  `vcpkg`, covering `Zlib`, `MIT`, `BSD-3-Clause`, and `Apache-2.0` components).

### 6. Baseline Updates

Upgrading `vcpkg-configuration.json` or adding new ports requires updating
[THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) and recording a
superseding ADR or addendum after auditing licenses and transitive dependencies.

## Consequences

- Reproducible, pinned native dependency resolution across Windows, Linux, and
  macOS without committing binaries, submodules, or third-party source trees.
- Keeps the runtime dependency surface to a single permissive library (`SDL3`)
  and excludes `dbus`/`ibus` on Linux.
- Preserves the acyclic module boundary in `ADR-0003`: `src/core/` and
  `src/presentation/` remain completely free of SDL and OS headers.
