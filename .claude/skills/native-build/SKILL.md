---
name: native-build
description: >-
  Configure, build, and test native C++20 targets with CMake 3.22+, Ninja,
  CMakePresets.json, pinned vcpkg manifest mode, and CTest. Activate when
  editing CMake files, presets, vcpkg manifests, or running native builds.
---

<!-- GENERATED ADAPTER: edit .agents/skills/native-build/SKILL.md and run `python tools/sync_agent_skills.py` -->

# Native Build

Follow [ADR-0003](../../../docs/decisions/ADR-0003-technical-foundation-and-cpp-architecture.md)
and pinned versions in [ADR-0005](../../../docs/decisions/ADR-0005-native-dependencies-and-vcpkg-baseline.md).

## Activation

- **Use when:** editing `CMakeLists.txt`, `cmake/*.cmake`,
  [CMakePresets.json](../../../CMakePresets.json), [vcpkg.json](../../../vcpkg.json),
  [vcpkg-configuration.json](../../../vcpkg-configuration.json), build scripts,
  or executing CMake/Ninja/CTest builds.
- **Skip when:** running only Python verification tooling under `tools/`.

## Procedure

1. **Keep builds out-of-source and explicit:** Reject in-source builds in the
   root `CMakeLists.txt`. List every source file explicitly (no recursive
   `file(GLOB)` for production targets) and keep `CMAKE_EXPORT_COMPILE_COMMANDS ON`.
2. **Resolve dependencies reproducibly:**
   - Use `find_package(<Pkg> CONFIG REQUIRED)` in CMake (`SDL3`, `Catch2 3`).
   - Use pinned manifest mode via `vcpkg.json` and `vcpkg-configuration.json`
     (`VCPKG_ROOT` set to standalone `vcpkg` or Visual Studio's bundled `VC/vcpkg`),
     or `system-debug` / `system-release` presets for system-installed packages.
   - Keep `vcpkg_installed/` inside `build/<preset>/` (and git-ignored).
3. **Use presets for Debug and Release:**
   - On Windows x64, load MSVC `vcvars64.bat`, set `VCPKG_ROOT`, and run
     `cmake --preset win64-debug` / `win64-release` (or `tools/build_win64.ps1`).
   - Build via `cmake --build --preset <name>`.
   - Test via `ctest --preset <name>` (fails if zero tests are registered).
4. **Enable sanitizers on GCC/Clang Debug:** Use `linux-debug` / `macos-debug`
   (`EBN_ENABLE_SANITIZERS=ON`, see [Sanitizers.cmake](../../../cmake/Sanitizers.cmake)).

## Constraints

- Never use unpinned `FetchContent` branches/tags, Git submodules (`160000`), or
  checked-in compiled libraries.
- Never update the `vcpkg` baseline or add a dependency without first auditing
  its license and updating [THIRD_PARTY_NOTICES.md](../../../THIRD_PARTY_NOTICES.md)
  and an ADR.
- Keep `CMakePresets.json` compatible with CMake `3.22+` (`version: 3`); store
  machine-specific overrides in git-ignored `CMakeUserPresets.json`.

## Acceptance Criteria

- In-source `cmake .` is rejected with a clear fatal error.
- `win64-debug` and `win64-release` configure, build, and pass `ctest` cleanly.
- Zero build artifacts or `vcpkg_installed/` files appear in `git status -sb`.
