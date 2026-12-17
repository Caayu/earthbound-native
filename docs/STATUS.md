# Project Status

> **Last updated:** 2026-12-17  
> **Active milestone:** `v0.1.0-C` — Native Runtime Foundation *(In progress)*  
> **Overall status:** `v0.1.0-B` merged into `main` at `3a64b13` (PR #1, all CI checks passed); `v0.1.0-C` authorized and executing on `feat/v0.1.0-c-native-runtime`  
> **Branch:** `feat/v0.1.0-c-native-runtime` (branched from `main` at `3a64b13`; local only, **no push performed**)  
> **Approved repository license:** `MIT` (exclusively for original code, tools, and docs; copyright holder `Caayu`; see `LICENSE` and [ADR-0004](decisions/ADR-0004-repository-license.md); GitHub `licenseInfo` confirmed `mit`)

## Block Checkpoint (`v0.1.0-C`)

| Block | Scope | Status | Commit / Verification |
| --- | --- | --- | --- |
| 0 | Push `v0.1.0-B`, open PR #1, pass CI (`ubuntu-latest` 3.10/3.12, `windows-latest` 3.12, `macos-latest` 3.12), merge to `main`, create `feat/v0.1.0-c-native-runtime` | Done | Merged PR #1 at `3a64b13` (8/8 checks passed across `push` run `50154228050` and `pull_request` run `50154279701` after rerunning transient macOS queue timeout) |
| 1 | `ADR-0005` (pinned `SDL3` `3.4.16#1`, `Catch2` `3.16.0`, `vcpkg` baseline `6ade29bb`), `docs/decisions/README.md`, `THIRD_PARTY_NOTICES.md` | Done | `25988c6`; `check_docs_links` 116/116 |
| 2 | Five `v0.1.0-C` Agent Skills (`cpp-engineering`, `native-build`, `pixel-rendering`, `platform-portability`, `release-engineering`), `GEMINI.md`, `docs/ROADMAP.md`, `vcpkg.json`, `vcpkg-configuration.json`, CMake/Ninja/Presets skeleton | Done | `79fdba4` + `HEAD`; `check_skills` 9/9, `check_docs_links` 145/145 |
| 3 | `src/core` (types, monotonic integer-ns clock/metrics) & `src/presentation` (viewport, integer scaling, coordinate conversion, framebuffer, bitmap font, procedural demo scene, HUD) | Pending | — |
| 4 | `src/platform` (SDL3 RAII host, window/fullscreen/borderless, input, `SDL_Renderer`, BMP capture) & `src/app` (`main.cpp` game loop & CLI) | Pending | — |
| 5 | `tests/cpp` (`Catch2 v3` + `CTest`), Debug & Release Windows x64 builds, real-window validation & local visual captures (`local/evidence/`) | Pending | — |
| 6 | PowerShell reproducible build/stage/run script (`tools/build_win64.ps1`), staged Release deliverable (`dist/win64-release/`), CI/README/CHANGELOG/evidence closeout | Pending | — |

## Previous Completed Milestones

- **`v0.1.0-A`** — Completed on `main` at `94519a8` ([evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md)).
- **`v0.1.0-B`** — Completed on `main` at `3a64b13` (PR #1, [evidence-v0.1.0-B.md](testing/evidence-v0.1.0-B.md)).

## Environment & Local State

- **OS / Shell:** Windows, PowerShell 5.1
- **Python:** `3.15.2` (stdlib only)
- **Git:** `2.52.0.windows.1` (`core.hooksPath = .githooks` set locally)
- **Native toolchain:** Visual Studio 18 Community (`MSVC 14.52.37025`, `cl 19.52.37029` for x64), bundled `vcpkg` (`2026-09-26-51bf87ca6e9bf3e622d84ff323bd202ab1ca0c0b`), CMake `4.3.4`, Ninja `1.13.2`
- **Local `vcpkg` cache:** Warmed in `%LOCALAPPDATA%\vcpkg\archives` for `sdl3:x64-windows@3.4.16#1` and `catch2:x64-windows@3.16.0` (verified via temp probe before editing repo)
- **Remote repository:** `https://github.com/Caayu/earthbound-native.git` (`PUBLIC`; `main` at `3a64b13`; `feat/v0.1.0-b-project-foundation` deleted after merge)
- **Local ROM:** `EarthBound (USA).sfc` (3,145,728 bytes, untracked, git-ignored at `.gitignore:10`, untouched)
- **Local candidates:** `candidates/` (5 clones, untracked, git-ignored at `.gitignore:129`, none incorporated)

## Resume Immediately If Interrupted

1. Run `git status -sb`, `git log -n 5 --oneline`, and `python tools/install_hooks.py --check`.
2. Continue the next pending block in the table above using [docs/NEXT_TASKS.md](NEXT_TASKS.md) on `feat/v0.1.0-c-native-runtime`.
