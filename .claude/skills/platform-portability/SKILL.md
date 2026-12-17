---
name: platform-portability
description: >-
  Maintain cross-platform Windows, Linux, and macOS contracts for native window
  lifecycle, HiDPI, fullscreen modes, UTF-8 paths, monotonic timing, and
  endianness-safe code under src/.
---

<!-- GENERATED ADAPTER: edit .agents/skills/platform-portability/SKILL.md and run `python tools/sync_agent_skills.py` -->

# Platform Portability

Follow cross-platform rules in [ADR-0003](../../../docs/decisions/ADR-0003-technical-foundation-and-cpp-architecture.md)
(Tier 1: Windows x64, Linux x64; Tier 2: macOS arm64).

## Activation

- **Use when:** writing or modifying `src/platform/`, `src/app/`, `src/core/`
  timing/endianness code, filesystem/CLI path handling, or CI matrix jobs.
- **Skip when:** checking repo-level LF endings or `.gitignore` alone (handled
  by `quality-gates`).

## Procedure

1. **Isolate OS and SDL3 details:** Keep all `<SDL3/...>` includes inside
   `src/platform/*.cpp`. Never include `<windows.h>`, `<unistd.h>`, or platform
   headers in `src/core/` or `src/presentation/`.
2. **Use physical pixels for rendering:** Create windows with
   `SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY`. Track both logical
   window size (`SDL_GetWindowSize`) and drawable pixel size
   (`SDL_GetWindowSizeInPixels`), updating layout on resize, pixel-size, and
   display-scale events.
3. **Support portable fullscreen modes:**
   - `Windowed`: bordered, resizable window (restoring prior size/mode cleanly).
   - `Borderless`: `SDL_SetWindowFullscreenMode(w, nullptr)` +
     `SDL_SetWindowFullscreen(w, true)`.
   - `ExclusiveFullscreen`: desktop/closest `SDL_DisplayMode` via
     `SDL_GetDesktopDisplayMode`, degrading safely without crashing on drivers
     that lack exclusive modes (e.g., `dummy`).
4. **Use monotonic integer nanoseconds:** Read `SDL_GetTicksNS()` (or inject
   `int64_t` nanoseconds in tests) instead of floating-point wall-clock deltas.
   Clamp negative deltas defensively.
5. **Keep scripts and paths portable:** Handle paths as UTF-8
   (`std::filesystem::path` where needed); keep Windows PowerShell helper scripts
   pure 7-bit ASCII with LF endings so PowerShell 5.1 parses them without BOM.

## Constraints

- Never assume `SDL_Init` succeeds with a GPU driver in headless CI; keep
  automated host tests runnable under `SDL_VIDEODRIVER=dummy` while always
  verifying interactive releases on a real desktop window.
- Never claim a platform is confirmed unless executed and observed cleanly.

## Acceptance Criteria

- Window init, resize, borderless, exclusive fullscreen, and close execute
  cleanly with exit code `0` on Windows x64 and under `SDL_VIDEODRIVER=dummy`.
- Linux `vcpkg.json` enables only `x11` and `wayland` (no `ibus`/`dbus`).
