# Next Tasks

## Completed Milestones

- **`v0.1.0-A`** — Completed on `main` at `94519a8`
  ([evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md)).
- **`v0.1.0-B`** — Merged into `main` via PR #1 at `3a64b13` after all remote
  GitHub Actions checks passed (`ubuntu-latest` 3.10/3.12, `windows-latest`
  3.12, `macos-latest` 3.12; [evidence-v0.1.0-B.md](testing/evidence-v0.1.0-B.md)).

## Active Milestone: `v0.1.0-C` — Native Runtime Foundation

Branch: `feat/v0.1.0-c-native-runtime` (do **not** advance to `v0.1.0-D`).

- [x] **Block 0 — Close `v0.1.0-B` & branch `v0.1.0-C`**
  - Acceptance: PR #1 merged to `main` after CI passed (`3a64b13`); `main` fast-forwarded; `feat/v0.1.0-c-native-runtime` checked out; GitHub `licenseInfo` reports `mit`.
- [x] **Block 1 — `ADR-0005` & `THIRD_PARTY_NOTICES.md`**
  - Acceptance: `vcpkg` Git registry baseline (`6ade29bbd5a4c7e99439ec52adbc63c073953a57`), `SDL3` `3.4.16#1` (`Zlib AND MIT AND Apache-2.0 AND BSD-3-Clause`, `ibus`/`dbus` excluded), and `Catch2` `3.16.0` (`BSL-1.0`) recorded with exact SHAs before adding `vcpkg.json` or build files; `python tools/check_docs_links.py --repo-root .` exits `0`.
- [ ] **Block 2 — `v0.1.0-C` Agent Skills & CMake/Ninja/vcpkg skeleton**
  - Acceptance: Five skills (`cpp-engineering`, `native-build`, `pixel-rendering`, `platform-portability`, `release-engineering`) pass `python tools/check_skills.py --repo-root .` and stay concise (`<= 200` lines); `GEMINI.md` and `docs/ROADMAP.md` synced; `vcpkg.json`, `vcpkg-configuration.json`, `CMakeLists.txt`, `CMakePresets.json`, and `cmake/` enforce ISO C++20, reject in-source builds, and use Ninja + pinned manifest mode; `.gitignore` includes `vcpkg_installed/`.
- [ ] **Block 3 — `src/core` & `src/presentation`**
  - Acceptance: Pure C++20 stdlib modules (zero OS/SDL headers) implementing fixed-width types, monotonic integer-nanosecond `FrameClock` and `FrameMetrics`, `256x224` `Framebuffer`, centered integer scaling (`Square1x1` and optional `Par8x7`, including 4K `3840x2160` -> `9x` `2304x2016`), HiDPI/viewport coordinate conversions, original 5x7 bitmap font, procedural demo scenes (`Calibration`, `Grid`), and optional diagnostic HUD buffer.
- [ ] **Block 4 — `src/platform` & `src/app`**
  - Acceptance: RAII `SDL3` host hidden behind private headers supporting safe init/shutdown, resizable window, `Windowed` / `Borderless` / `ExclusiveFullscreen`, events & input, nearest-neighbor `SDL_Renderer` presentation, BMP capture, CLI flags, and fixed-timestep game loop separating logical update from rendering.
- [ ] **Block 5 — `Catch2 v3` tests, Debug/Release builds & live window validation**
  - Acceptance: `win64-debug` and `win64-release` configure, build with zero warnings (`/WX`), and pass `ctest --preset win64-debug` and `ctest --preset win64-release` (covering viewport, integer scaling, coordinate conversion, timing, resizing, and subsystem init). Live Windows window verified (not dummy-only) for windowed render, real resize, borderless/exclusive fullscreen, and clean exit, with local procedural captures stored strictly in git-ignored `local/evidence/`.
- [ ] **Block 6 — Playable Release delivery, script, CI & documentation closeout**
  - Acceptance: `tools/build_win64.ps1` (pure ASCII, LF, PowerShell 5.1) reproducibly configures, builds, tests, stages `dist/win64-release/` (with `earthbound-native.exe`, `SDL3.dll`, `LICENSE`, `THIRD_PARTY_NOTICES.md`, `licenses/sdl3-copyright.txt`, `SHA256SUMS.txt`), and runs the demo; `README.md`, `CHANGELOG.md`, `.github/workflows/ci.yml`, `docs/testing/README.md`, `docs/testing/evidence-v0.1.0-C.md`, `docs/STATUS.md`, and `docs/NEXT_TASKS.md` updated; all Python quality gates exit `0`; zero proprietary content tracked; local ROM untouched.
