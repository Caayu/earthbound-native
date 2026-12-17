# ADR-0003: Technical Foundation & C++ Architecture

- **Status:** Accepted
- **Date:** 2026-12-17
- **Milestone:** `v0.1.0-B`

## Context

In `v0.1.0-B`, all five local external reference repositories under `candidates/`
were audited for licensing, provenance, and transitive dependencies
([2026-12-17-candidate-audit.md](../audit/2026-12-17-candidate-audit.md)).
Three lack any license (`BrianPugh-earthbound`, `EarthBoundRecomp`,
`Herringway-ebsrc`), `Phase-Distorter` carries an `MIT` root license while
deriving its generated program from unlicensed `Herringway/ebsrc` (and bundling
`LGPL-2.1-or-later` `spc_dsp`, prebuilt binaries, and game screenshots), and
`snesrecomp` uses `PolyForm-Noncommercial-1.0.0` (non-OSI, incompatible with a
pure `MIT` repository, with six uninitialized submodules and no MSVC support on
Windows).

Before `v0.1.0-C` introduces the first native build skeleton and classic
pixel-art presentation prototype ([ADR-0002](ADR-0002-initial-graphics-direction.md)),
the project needs a simple, maintainable, high-performance, cross-platform
technical baseline.

## Decision

### 1. Implementation Path

- `earthbound-native` starts as an **independent, clean-room C++ codebase** with
  **zero** source files, binaries, or submodules incorporated from `candidates/`.
- Any future third-party library must come from its canonical upstream under a
  compatible, verified SPDX license, recorded in
  [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) and approved via ADR.
- **Scope boundary:** No `CMakeLists.txt`, C++ source file, or renderer is
  implemented in `v0.1.0-B`; implementation begins only after explicit approval
  of `v0.1.0-C`.

### 2. C++ Standard

- Adopt **ISO C++20** (ISO/IEC 14882:2020) with `CMAKE_CXX_STANDARD_REQUIRED ON`
  and `CMAKE_CXX_EXTENSIONS OFF`.
- **Rationale:** C++20 is broadly supported across current MSVC, GCC, and Clang
  toolchains and provides `<span>`, `<bit>`, `std::endian`, `concepts`,
  designated initializers, and stronger `constexpr` support without incurring
  the uneven standard-library rollout of C++23.
- Prefer standard fixed-width integer types (`<cstdint>`) across binary parsing,
  pixel buffers, timing, and state boundaries.

### 3. Compiler Toolchains & Warning Policy

| Platform | Supported Compilers (Baseline for `v0.1.0-C+`) |
| --- | --- |
| Windows (x64) | MSVC v143+ (Visual Studio 2022 or newer); `clang-cl` compatible |
| Linux (x64) | GCC 12+ or Clang 16+ |
| macOS (arm64) | Apple Clang 15+ (Xcode 15+) |

- Source files must be UTF-8 encoded without BOM and use LF line endings
  (`.gitattributes` / `.editorconfig`).
- **Warning baseline:**
  - MSVC: `/W4 /permissive- /utf-8 /EHsc` (with `/WX` in CI).
  - GCC / Clang: `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion` (with
    `-Werror` in CI).
- Avoid compiler-specific extensions in portable modules; isolate any necessary
  pragmas or attributes in dedicated headers under `src/core/` or `src/platform/`.

### 4. Build System

- Adopt **CMake 3.22+** as the single build-system generator, targeting
  **Ninja** as the primary developer and CI build tool (with Visual Studio
  generators remaining supported on Windows when needed).
- Introduce a checked-in `CMakePresets.json` in `v0.1.0-C` for reproducible
  `debug`, `release`, and `ci-*` configure/build/test presets, keeping local
  overrides in git-ignored `CMakeUserPresets.json`.
- Enable `CMAKE_EXPORT_COMPILE_COMMANDS ON` for Ninja/Makefile builds so editors
  and static analyzers share accurate compiler flags.
- List source files explicitly in `CMakeLists.txt` (avoid recursive `file(GLOB)`
  for production targets).
- Reject in-source builds at configure time.

### 5. Dependency Management

- **`v0.1.0-B` baseline:** Zero external dependencies; repository tools and tests
  use Python 3.10+ standard library only.
- **`v0.1.0-C+` native dependencies:**
  1. Resolve dependencies through **CMake `find_package(<Pkg> CONFIG REQUIRED)`**
     so system packages (Linux/Homebrew) and CI caches work cleanly offline.
  2. Support **vcpkg in manifest mode** (`vcpkg.json` + `vcpkg-configuration.json`
     pinned to an explicit registry baseline commit SHA) as the standard opt-in
     cross-platform dependency provider when system packages are absent (notably
     on Windows).
  3. **Forbidden defaults:** No unpinned `FetchContent` branches/tags, no Git
     submodules (`160000` remains blocked by `tools/check_staged.py`), and no
     checked-in prebuilt libraries or archives.
  4. **Governance gate:** Every new dependency requires SPDX license
     verification (prefer `MIT`, `zlib`, `BSD-2/3-Clause`, `ISC`, `BSL-1.0`, or
     `Apache-2.0`), an entry in `THIRD_PARTY_NOTICES.md`, and an ADR.

### 6. Testing & Verification Strategy

- **Repository tooling & guards:** Python 3.10+ stdlib `unittest`
  (`python -m unittest discover -s tests -v`), executed locally and in CI.
- **Native C++ tests (`v0.1.0-C+`):**
  - **CTest** as the unified test runner (`ctest --preset ...`).
  - **Catch2 v3** (`BSL-1.0`, permissive) as the target C++ unit-test framework
    (to be formally introduced via `THIRD_PARTY_NOTICES.md` and an ADR when the
    first native test target is added in `v0.1.0-C`).
  - Enable **AddressSanitizer (ASan)** and **UndefinedBehaviorSanitizer (UBSan)**
    in Linux/macOS Debug CI presets once C++ targets exist.
- **Fixture & IP rule:** Automated tests must use **only synthetic, original, or
  verifiably licensed content**. Never read, modify, extract, or distribute the
  original ROM or game assets in automated tests.
  - For the `v0.1.0-C` presentation demo, generate deterministic test patterns
    **procedurally in memory** (e.g., grid, checkerboard, border-alignment, and
    color-bar patterns) so zero tracked binary images are needed unless a future
    ADR explicitly allowlists an original fixture per
    [ADR-0001](ADR-0001-repository-security-and-pre-commit.md).

### 7. Future Module Organization

Planned directory layout starting in `v0.1.0-C` (respecting `.gitignore` rules,
which reserve `build/`, `out/`, `bin/`, `external/`, and `vendor/` for ignored
local artifacts):

```text
src/
  core/          # Platform-independent types, endianness, fixed-point/time math, hashing
  presentation/  # Pure ADR-0002 viewport, integer-scale, PAR/DAR, and frame-pacing logic (no GPU/OS)
  platform/      # Thin OS abstraction: window, events, graphics backend, input, audio
  assets/        # User-supplied local ROM validation and runtime/local loader (v0.2.0+)
  app/           # Executable entry point, CLI parsing, and module wiring
cmake/           # Reusable CMake helpers (warnings, sanitizers, options)
tools/           # Python 3.10+ stdlib repository and developer scripts
tests/           # Python unittest suites (active) and future C++ tests (tests/cpp/)
```

- **Dependency direction (strictly acyclic):**
  - `core` depends on the C++20 standard library only.
  - `presentation` depends on `core` only (enabling fast headless unit tests of
    scaling math up to 4K without creating a GPU context).
  - `platform` depends on `core` and `presentation` (plus the approved host/GPU
    library behind private implementation headers).
  - `assets` depends on `core` (never reads paths outside explicit user input).
  - `app` wires the modules together.

### 8. Cross-Platform Strategy

- **Tier 1 (Primary — CI-gated):** Windows x64 and Linux x64.
- **Tier 2 (Secondary — validated when runner/hardware permits):** macOS arm64
  (Apple Silicon); Linux arm64 planned for later evaluation.
- **Note on current vs. planned support:** In `v0.1.0-B`, only the Python
  tooling and security guards exist (confirmed locally on Windows; CI configured
  for Windows, Linux, and macOS). Native C++ builds are **planned** for
  `v0.1.0-C`.
- **Portability contracts:**
  - Never include `<windows.h>`, `<unistd.h>`, or GPU headers inside `core/` or
    `presentation/`.
  - Treat filesystem paths as UTF-8 via `std::filesystem::path` and avoid
    hardcoded path separators.
  - Represent frame timing with monotonic integer nanoseconds (`int64_t`) rather
    than floating-point accumulation (e.g., for NTSC SNES ~60.0988 Hz pacing).
  - Keep all developer/CI scripts cross-platform Python (no POSIX-only shell
    assumptions except `.githooks/pre-commit`, which runs under Git's `/bin/sh`).

### 9. Graphics Backend Selection Criteria

Aligned with [ADR-0002](ADR-0002-initial-graphics-direction.md), the graphics
backend selected for `v0.1.0-C` must satisfy all of the following criteria:

1. **Cross-platform longevity:** Native support across Windows, Linux (X11 and
   Wayland), and macOS (Metal) without depending on deprecated APIs.
2. **Permissive licensing:** `MIT`, `zlib`, `BSD`, or `Apache-2.0` (compatible
   with `MIT`, no copyleft relinking burden).
3. **Faithful pixel presentation:** Exact nearest-neighbor sampling (zero forced
   bilinear filtering) and deterministic integer scaling up to `3840x2160` (4K),
   plus clean letterbox/pillarbox clearing and optional user-selected aspect
   ratio correction (e.g., 8:7 PAR / 4:3 DAR vs. 1:1 square pixels).
4. **HiDPI & frame pacing:** Accurate physical-pixel drawable sizing on high-DPI
   displays and predictable swapchain/VSync presentation controls.
5. **Minimal footprint & maintainability:** Small API surface suitable for
   displaying a 2D framebuffer without maintaining thousands of lines of raw
   synchronization boilerplate.
6. **Testability:** Pure layout math tested headlessly in `presentation/`, plus
   software/dummy backend or offscreen readback capability where supported for
   smoke verification in CI.
7. **Packaging & ecosystem:** First-class CMake `CONFIG` package and
   availability in `vcpkg`, Homebrew, and major Linux distributions.

- **Shortlisted candidate (finalized in `v0.1.0-C` ADR):** **SDL3** (`zlib`
  license), starting with `SDL_Renderer` (nearest-neighbor scale mode and
  explicit integer destination rectangles) and unifying windowing, HiDPI, input,
  and audio over native platform drivers (D3D12/D3D11, Vulkan, Metal, OpenGL).
  `SDL_GPU` remains a clean future upgrade path within the same dependency if
  explicit swapchain/shader control is ever warranted by a separate ADR.
- **Rejected for the initial `v0.1.0-C` prototype:**
  - *Raw Vulkan / Direct3D 12 / Metal:* disproportionate boilerplate and
    platform-specific maintenance for an initial 2D nearest-neighbor presenter.
  - *OpenGL 2.1:* deprecated on macOS and unnecessary given modern abstraction
    layers.
  - *Multi-library stacks (e.g., GLFW + bgfx / wgpu-native):* heavier transitive
    build/toolchain footprint than a single `SDL3` dependency.

## Consequences

- Keeps `v0.1.0-B` strictly free of third-party dependencies, binary blobs, and
  premature renderer code while giving `v0.1.0-C` an unambiguous blueprint.
- Preserves compatibility with the repository's `MIT` license
  ([ADR-0004](ADR-0004-repository-license.md)) and `ADR-0001` security guards.
- Deferring the final `SDL3` / `Catch2` lock-in to a dedicated `v0.1.0-C` ADR
  ensures exact pinned versions and `THIRD_PARTY_NOTICES.md` entries are
  verified against live upstream releases when first added.
