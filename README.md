# EarthBound Native

[![CI](https://github.com/Caayu/earthbound-native/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Caayu/earthbound-native/actions/workflows/ci.yml)

An independent, clean-room native reimplementation and digital-preservation
project targeting *EarthBound* (USA) / *Mother 2* (Japan) on modern desktop
platforms, built without distributing any copyrighted game code or assets.

## Current Status

- **Milestone:** `v0.1.0-C` — Native Runtime Foundation *(Completed locally on
  `feat/v0.1.0-c-native-runtime`; awaiting push/PR review)*.
- **Implemented today:**
  - **Native C++20 runtime prototype (`earthbound-native`):** ISO C++20, CMake
    3.22+ (`CMakePresets.json`), Ninja, pinned `vcpkg` manifest mode (`SDL3`
    `3.4.16#1`, `Catch2` `3.16.0`), and RAII ownership with zero SDL/OS headers
    leaking outside `src/platform/*.cpp`.
  - **Classic pixel-art presentation ([ADR-0002](docs/decisions/ADR-0002-initial-graphics-direction.md)):**
    Experimental `256x224` `ARGB8888` framebuffer, nearest-neighbor sampling,
    centered integer scaling (verified up to native 4K `3840x2160` at `9x` =
    `2304x2016`), optional `8:7` PAR toggle, resizable window, borderless and
    exclusive fullscreen modes, monotonic integer-nanosecond fixed-timestep
    loop, original procedural demo scenes (`Calibration` and `Grid`) with a
    built-in 5x7 bitmap font, optional diagnostic HUD overlay (FPS, frametime,
    resolution, scale, mode, renderer), and BMP frame capture.
  - **Automated verification:** `Catch2 v3` + `CTest` suites (`tests/cpp/`) plus
    Python 3.10+ stdlib guards, link/skill validators, and `unittest` suites
    (`tools/`, `tests/`), all using synthetic/original fixtures only.
  - **Multi-agent interoperability ([ADR-0006](docs/decisions/ADR-0006-multi-agent-interoperability.md)):**
    `AGENTS.md` as single source of truth, lean `GEMINI.md` and `CLAUDE.md`
    entrypoints, 9 canonical Agent Skills (`.agents/skills/`), deterministic
    symlink-free Claude Code adapters (`.claude/skills/`), conservative
    `.claude/settings.json` and `.codex/config.toml`, and universal
    [docs/HANDOFF.md](docs/HANDOFF.md).
  - **Not yet implemented:** ROM asset loader, core game execution layer, audio
    pipeline, and save persistence (deferred to `v0.2.0+`).

See [docs/STATUS.md](docs/STATUS.md) for the live checkpoint,
[docs/NEXT_TASKS.md](docs/NEXT_TASKS.md) for acceptance criteria, and
[docs/ROADMAP.md](docs/ROADMAP.md) for milestone boundaries.

## Technical Principles

- **Clean-room authorship:** Original code only. Local reference clones under
  `candidates/` are git-ignored and excluded unless audited, compatibly
  licensed, and approved via ADR.
- **Strict IP and binary isolation:** ROMs, patches, saves, save states, game
  screenshots, compiled binaries, and symlinks (`120000`) are blocked by
  `.gitignore`, `.githooks/pre-commit`, and CI
  ([ADR-0001](docs/decisions/ADR-0001-repository-security-and-pre-commit.md)).
- **Faithful pixel-art presentation:** Exact integer scaling, nearest-neighbor
  sampling, optional `8:7` PAR correction, and consistent frame pacing — no
  AI/ML upscaling, frame generation, or mandatory post-processing effects
  ([ADR-0002](docs/decisions/ADR-0002-initial-graphics-direction.md)).
- **Minimal, pinned dependencies:** Repository scripts use Python 3.10+ stdlib
  only. Native dependencies are gated by SPDX compatibility,
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), and an ADR
  ([ADR-0003](docs/decisions/ADR-0003-technical-foundation-and-cpp-architecture.md),
  [ADR-0005](docs/decisions/ADR-0005-native-dependencies-and-vcpkg-baseline.md)).
- **Evidence-based verification:** Every milestone logs exact commands, exit
  codes, and results under `docs/testing/`.

## Repository Layout

Dependencies inside `src/` remain strictly acyclic so `core` and `presentation`
stay testable without a GPU context or OS headers:

```text
src/
  core/           # C++20 stdlib only: fixed-width types, FrameClock, FrameMetrics
  presentation/   # Depends on core: viewport math, 256x224 Framebuffer, font, demo scenes, HUD
  platform/       # Depends on core + presentation + PRIVATE SDL3::SDL3: RAII host & renderer
  app/            # Entry point, CLI parsing, fixed-timestep loop wiring
cmake/            # Warning and sanitizer CMake helpers
tests/
  cpp/            # Catch2 v3 + CTest native suites (unit + dummy-driver host tests)
  test_*.py       # Python unittest suites (synthetic fixtures only)
tools/            # Python guards/validators/sync + build_win64.ps1
.agents/skills/   # 9 canonical Agent Skills (single source of truth)
.claude/          # Synced Claude Code skill adapters + conservative settings.json
.codex/           # Conservative project-scoped config.toml (no pinned models)
.githooks/        # Fail-closed pre-commit guard (LF, mode 100755)
.github/          # CI workflow, issue forms, PR template
docs/             # ADRs (0001..0006), audits, testing evidence, STATUS, NEXT_TASKS, HANDOFF
```

## Requirements

- **Repository tooling & guards:** Git (with POSIX `/bin/sh` for hooks;
  included with Git for Windows) and Python 3.10+ (stdlib only).
- **Native C++20 build:**
  - CMake `3.22+` and Ninja.
  - C++20 compiler: MSVC v143+ (Visual Studio 2022 or newer) on Windows x64,
    GCC 12+ / Clang 16+ on Linux, or Apple Clang 15+ on macOS.
  - `vcpkg` (standalone `VCPKG_ROOT` or Visual Studio's bundled `VC\vcpkg`) for
    pinned manifest mode, or system-installed `SDL3` + `Catch2 v3` CMake
    packages (`system-debug` / `system-release` presets).

## Setup & Native Build

### 1. Clone and Enable Git Hooks

```powershell
git clone https://github.com/Caayu/earthbound-native.git
cd earthbound-native
python tools/install_hooks.py
python tools/install_hooks.py --check
```

### 2. Build, Test, Stage & Run (Windows x64 — PowerShell)

`tools/build_win64.ps1` automatically loads `vcvars64.bat`, locates `vcpkg`,
runs CMake/Ninja/CTest presets, and stages a self-contained git-ignored bundle
under `dist\win64-release\` (with `SDL3.dll`, `LICENSE`,
`THIRD_PARTY_NOTICES.md`, `licenses\sdl3-copyright.txt`, and `SHA256SUMS.txt`):

```powershell
# Debug build + CTest (warnings as errors)
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Debug -WarningsAsErrors -Test

# Release build + CTest + stage playable bundle in dist\win64-release\
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Release -WarningsAsErrors -Test -Stage

# Launch the staged Release demo
.\dist\win64-release\earthbound-native.exe
```

Or run `cmake` directly from an x64 Developer Command Prompt with `VCPKG_ROOT`
set (use `linux-debug`/`linux-release` on Linux with X11/Wayland dev headers,
`macos-debug`/`macos-release` on macOS, or `system-debug`/`system-release` for
system packages):

```sh
cmake --preset win64-release
cmake --build --preset win64-release
ctest --preset win64-release --output-on-failure
```

### Demo Controls & CLI Flags

- **Keys:** `WASD`/Arrows move crosshair, `Tab` switch scene (`Calibration` /
  `Grid`), `P`/`Space` pause, `R` reset, `F1` toggle HUD, `F2` toggle aspect
  ratio (`1:1` / `8:7`), `F10` cycle `Windowed`/`Borderless`/`Fullscreen`,
  `F11` toggle borderless fullscreen, `Alt+Enter` toggle exclusive fullscreen,
  `F12` capture BMP to git-ignored `local/evidence/`, `Esc` exit fullscreen or
  quit when windowed, `Q` quit.
- **CLI:** `--width`, `--height`, `--mode windowed|borderless|fullscreen`,
  `--aspect square|8:7`, `--scene calibration|grid`, `--hud` / `--no-hud`,
  `--vsync` / `--no-vsync`, `--max-frames <n>`, `--capture-bmp <path>`,
  `--version`, `--help`.

### 3. Repository Guards & Python Tests

```sh
python tools/install_hooks.py --check
python tools/check_staged.py --tracked --repo-root .
python tools/check_staged.py --staged --repo-root .
python tools/check_docs_links.py --repo-root .
python tools/sync_agent_skills.py --repo-root . --check
python tools/check_skills.py --repo-root .
python -m unittest discover -s tests -v
```

*(Optional)* Verify your own legally obtained local *EarthBound (USA)* ROM
read-only (kept untracked and git-ignored):
`python tools/verify_rom.py "path/to/EarthBound (USA).sfc"`.

## Working with AI Agents (Gemini, Claude Code & Codex)

All repository rules live in a single source of truth —
[AGENTS.md](AGENTS.md). See
[ADR-0006](docs/decisions/ADR-0006-multi-agent-interoperability.md) for the full
interoperability contract:

- **OpenAI Codex:** Reads `AGENTS.md` and `.agents/skills/*/SKILL.md` natively;
  optional `.codex/config.toml` applies conservative sandbox/approval defaults
  when the repo is trusted (no pinned model).
- **Gemini / Antigravity CLI:** Reads `AGENTS.md` and [GEMINI.md](GEMINI.md).
  Antigravity CLI (`1.6.0`) and modern Gemini CLI discover `.agents/skills/`
  natively; older Gemini CLI (`0.23.0`) uses the fallback index in `GEMINI.md`.
- **Claude Code:** Reads [CLAUDE.md](CLAUDE.md) (which imports `@AGENTS.md`) and
  `.claude/settings.json` (conservative `permissions.deny` rules only). Its
  project skills under `.claude/skills/` are generated deterministically from
  `.agents/skills/` without symlinks — always edit `.agents/skills/<name>/SKILL.md`
  and run `python tools/sync_agent_skills.py`.
- **Cross-agent handoff:** When switching agents or resuming an interrupted
  task, read [docs/STATUS.md](docs/STATUS.md),
  [docs/NEXT_TASKS.md](docs/NEXT_TASKS.md), and
  [docs/HANDOFF.md](docs/HANDOFF.md) rather than private transcripts.

## Target Platforms

| Platform | Tier | Python Tooling & Guards | Native C++20 Build (`v0.1.0-C`) |
| --- | --- | --- | --- |
| Windows x64 | Tier 1 (Primary) | **Confirmed** (local + PR #1 CI) | **Confirmed** (MSVC 14.52, Debug & Release, 17/17 CTest, live `direct3d11` 720p & 4K) |
| Linux x64 | Tier 1 (Primary) | **Confirmed** (PR #1 CI, Python 3.10 & 3.12) | Configured (`linux-debug`/`linux-release` + CI); **awaiting remote CI run** |
| macOS arm64 | Tier 2 (Secondary) | **Confirmed** (PR #1 CI, Python 3.12) | Configured (`macos-debug`/`macos-release` + CI); **awaiting remote CI run** |
| Linux arm64 | Tier 2 (Secondary) | Planned | Planned |

## Roadmap Summary

| Milestone | Focus | Status |
| --- | --- | --- |
| `v0.1.0-A` | Security guard, hardened `.gitignore`/`.gitattributes`, `verify_rom.py`, ADRs `0001`–`0002`, baseline governance | Completed (`94519a8`) |
| `v0.1.0-B` | Public repo docs, `MIT` license, candidate audit, `ADR-0003`–`0004`, CI workflow, link/skill validators, Agent Skills | Completed (PR #1, `3a64b13`) |
| `v0.1.0-C` | C++20/SDL3 native runtime, `ADR-0002` pixel-perfect demo (up to 4K), `Catch2` tests, 5 new skills, multi-agent interop | Completed locally (`feat/v0.1.0-c-native-runtime`) |
| `v0.2.0+` | Local ROM validation/asset loader, core execution layer, audio, input, saves, differential fidelity tests | Future |

## Proprietary Assets Policy & Licensing

- **Zero proprietary content is included or distributed.** Do not commit, upload
  in issues/PRs, or link to ROMs, patches, saves, save states, dumps, sprites,
  or screenshots of the original game.
- Original code, scripts, and documentation are licensed under the **MIT
  License** ([LICENSE](LICENSE), [ADR-0004](docs/decisions/ADR-0004-repository-license.md)).
- External native dependencies (`SDL3` `3.4.16#1` and test-only `Catch2`
  `3.16.0`) are resolved externally at build time (zero vendored code) and
  documented in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and
  [ADR-0005](docs/decisions/ADR-0005-native-dependencies-and-vcpkg-baseline.md).
  All five local `candidates/` clones remain excluded (0/5 incorporated).

## Disclaimer

*EarthBound Native* is an independent research, software-engineering, and
digital-preservation project. It is **not** affiliated with, endorsed by,
sponsored by, or associated with Nintendo Co., Ltd., APE Inc., Creatures Inc.,
Shigesato Itoi, or HAL Laboratory, Inc. *EarthBound*, *Mother 2*, and *Super
Nintendo Entertainment System* are trademarks of their respective owners.
