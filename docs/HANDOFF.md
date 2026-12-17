# Cross-Agent Handoff

> **Last updated:** 2026-12-17  
> **Protocol:** Universal resume record for Gemini / Antigravity CLI, Claude Code, and OpenAI Codex ([ADR-0006](decisions/ADR-0006-multi-agent-interoperability.md)). Never rely on private agent transcripts or machine-local paths.

## Current Branch & Commit

- **Branch:** `feat/v0.1.0-c-native-runtime` (branched from `main` at `3a64b13`; local only, **not pushed**)
- **Latest milestone closeout commit:** `HEAD` (see `git log -n 1 --oneline` and [STATUS.md](STATUS.md) for the exact commit table)
- **Base `main`:** `3a64b13` (PR #1 merged `v0.1.0-B` after all CI checks passed)

## Stage Objective

Complete **`v0.1.0-C` — Native Runtime Foundation** (including the first working Windows x64 C++20/SDL3 pixel-perfect executable, Catch2 v3 tests, live real-window validation, five new Agent Skills, reproducible PowerShell build/stage script, and multi-agent interoperability for Gemini, Claude Code, and Codex). Do **not** advance to `v0.1.0-D` without explicit user approval.

## Completed Work

- Closed `v0.1.0-B`: pushed branch, opened PR #1, passed all 8 GitHub Actions checks (`ubuntu-latest` 3.10/3.12, `windows-latest` 3.12, `macos-latest` 3.12), merged to `main` at `3a64b13`, confirmed GitHub `MIT` license detection.
- Pinned `SDL3` `3.4.16#1` (`Zlib AND MIT AND Apache-2.0 AND BSD-3-Clause`, `ibus`/`dbus` excluded on Linux) and `Catch2` `3.16.0` (`BSL-1.0`) on `vcpkg` baseline `6ade29bbd5a4c7e99439ec52adbc63c073953a57` ([ADR-0005](decisions/ADR-0005-native-dependencies-and-vcpkg-baseline.md), [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md)).
- Added `vcpkg.json`, `vcpkg-configuration.json`, `CMakeLists.txt`, `CMakePresets.json` (Ninja, CMake 3.22+ compatible), `cmake/CompilerWarnings.cmake`, and `cmake/Sanitizers.cmake`.
- Implemented 5 `v0.1.0-C` canonical skills (`cpp-engineering`, `native-build`, `pixel-rendering`, `platform-portability`, `release-engineering`; 9 total).
- Implemented acyclic ISO C++20 runtime: `src/core` (types, integer-ns `FrameClock`, `FrameMetrics`), `src/presentation` (viewport/integer scaling/8:7 PAR, coordinate conversions, `256x224` `Framebuffer`, original 5x7 bitmap font, `Calibration`/`Grid` procedural scenes, diagnostic HUD), `src/platform` (RAII `SDL3` host, `Windowed`/`Borderless`/`ExclusiveFullscreen`, input, nearest-neighbor `SDL_Renderer`, BMP capture), and `src/app` (`main.cpp` CLI + fixed-timestep loop).
- Added `tests/cpp` (`Catch2 v3` + `CTest`), `tools/build_win64.ps1`, and staged standalone Release bundle in git-ignored `dist/win64-release/` (with `SDL3.dll`, `LICENSE`, `THIRD_PARTY_NOTICES.md`, `licenses/sdl3-copyright.txt`, `SHA256SUMS.txt`).
- Added multi-agent interoperability ([ADR-0006](decisions/ADR-0006-multi-agent-interoperability.md)): `CLAUDE.md`, updated `GEMINI.md` and `AGENTS.md`, `tools/sync_agent_skills.py`, synced `.claude/skills/`, `.claude/settings.json`, `.codex/config.toml`, and extended `tools/check_skills.py` + `tests/test_check_skills.py`.

## Work in Progress

- None. All `v0.1.0-C` blocks are complete and awaiting user review and explicit authorization to push/open PR for `feat/v0.1.0-c-native-runtime` or start `v0.1.0-D`.

## Modified Files

- **Working tree:** Expected clean after final closeout commit (`git status -sb`).
- **Key tracked areas added/updated on branch:** `AGENTS.md`, `GEMINI.md`, `CLAUDE.md`, `.claude/`, `.codex/`, `.agents/skills/`, `.gitignore`, `.gitattributes`, `.editorconfig`, `.github/workflows/ci.yml`, `CMakeLists.txt`, `CMakePresets.json`, `vcpkg.json`, `vcpkg-configuration.json`, `cmake/`, `src/{core,presentation,platform,app}/`, `tests/cpp/`, `tests/test_check_skills.py`, `tools/{build_win64.ps1,sync_agent_skills.py,check_skills.py}`, `THIRD_PARTY_NOTICES.md`, `README.md`, `CHANGELOG.md`, `docs/{STATUS,NEXT_TASKS,ROADMAP,HANDOFF}.md`, `docs/decisions/ADR-0005*`, `docs/decisions/ADR-0006*`, `docs/testing/{README,evidence-v0.1.0-C}.md`.
- **Git-ignored local outputs (never commit):** `build/`, `dist/win64-release/`, `local/evidence/`.

## Architectural Decisions

- [ADR-0001](decisions/ADR-0001-repository-security-and-pre-commit.md) — Security guard, binary allowlist, zero symlinks/submodules.
- [ADR-0002](decisions/ADR-0002-initial-graphics-direction.md) — Nearest-neighbor, exact integer scaling (4K `9x` = `2304x2016`), optional 8:7 PAR, no generative filters.
- [ADR-0003](decisions/ADR-0003-technical-foundation-and-cpp-architecture.md) — ISO C++20, CMake 3.22+/Ninja, acyclic modules, strict warnings.
- [ADR-0004](decisions/ADR-0004-repository-license.md) — `MIT` license for original works only.
- [ADR-0005](decisions/ADR-0005-native-dependencies-and-vcpkg-baseline.md) — Pinned `SDL3` `3.4.16#1`, `Catch2` `3.16.0`, `vcpkg` baseline `6ade29bb`, `SDL_Renderer`.
- [ADR-0006](decisions/ADR-0006-multi-agent-interoperability.md) — Multi-agent entrypoints, symlink-free `.claude/skills/` adapter sync, handoff contract, safe configs.

## Tests & Checks Executed

- See [docs/testing/evidence-v0.1.0-C.md](testing/evidence-v0.1.0-C.md) for exact commands, exit codes, and durations.
- Summary: Windows x64 Debug & Release builds (`/WX`, 0 warnings), `ctest` `17/17` passed in both Debug (`0.56s`) and Release (`0.52s`), live Windows `direct3d11` window validated (720p & native 4K `3840x2160` pixel-exact `9x` borderless/fullscreen, resize, `F11`/`Esc`, `CloseMainWindow` exit `0`), `SHA256SUMS.txt` verified, all Python guards/validators/tests passed after final edits, and `codex debug prompt-input` verified live (9/9 skills + `AGENTS.md`).

## Known Errors

- None open in [BUG_REGISTRY.md](BUG_REGISTRY.md). Two transient defects caught and fixed before closeout (see [evidence-v0.1.0-C.md](testing/evidence-v0.1.0-C.md)): `framebuffer_to_drawable_rect` ceiling-division fix for `Par8x7` round-trip inversion, and `test_timing.cpp` separation of `ClockConfig` sanitization from 60s NTSC catch-up pacing.

## Blockers

- **Remote CI for `v0.1.0-C` not yet run:** `feat/v0.1.0-c-native-runtime` is local only awaiting user authorization to push and open a PR (per [AGENTS.md](../AGENTS.md)).
- **Linux/macOS native builds & authenticated Claude Code turn:** Configured and statically checked; Linux/macOS native C++ compilation awaits remote CI, and Claude Code live interactive execution was not invoked to avoid spending external API quota (`.claude/settings.json` and `.claude/skills/` were validated statically).

## Recommended Next Action

1. Wait for explicit user approval to push `feat/v0.1.0-c-native-runtime` and open a PR against `main`.
2. After PR CI passes (including Linux/Windows/macOS native build jobs) and merges, wait for explicit user approval before starting `v0.1.0-D`.

## Handoff Protocol

- Read this file together with [STATUS.md](STATUS.md) and [NEXT_TASKS.md](NEXT_TASKS.md) at the start of any cross-agent or resumed session.
- Keep entries concise and link to ADRs/evidence instead of duplicating logs.
- Keep all ten required `##` headings intact (`tools/check_skills.py` validates them).
- Never record secrets, API keys, absolute machine paths, or proprietary game data here.
