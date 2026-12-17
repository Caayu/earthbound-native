# EarthBound Native

[![CI](https://github.com/Caayu/earthbound-native/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Caayu/earthbound-native/actions/workflows/ci.yml)

An independent, clean-room native reimplementation and digital-preservation
project targeting *EarthBound* (USA) / *Mother 2* (Japan) on modern desktop
platforms, built without distributing any copyrighted game code or assets.

## Current Status

- **Milestone:** `v0.1.0-D` — Classic Rendering Validation *(Completed locally on
  `feat/v0.1.0-d-classic-rendering-validation`; awaiting push/PR review)*.
- **Implemented & validated today (Classic scope only per [ADR-0002](docs/decisions/ADR-0002-initial-graphics-direction.md)):**
  - **Native C++20 runtime (`earthbound-native` `0.1.0-d`):** ISO C++20, CMake
    3.22+ (`CMakePresets.json`), Ninja, pinned `vcpkg` manifest mode (`SDL3`
    `3.4.16#1`, `Catch2` `3.16.0`), and RAII ownership with zero SDL/OS headers
    leaking outside `src/platform/*.cpp`.
  - **Validated Classic pixel-art presentation:**
    - Experimental `256x224` `ARGB8888` framebuffer with verified
      `SDL_SCALEMODE_NEAREST` sampling and zero interpolated colors (39-color
      discrete procedural palette).
    - Exact centered integer scaling validated from `1x` through **8K**:
      `1080p` (`4x` = `1024x896`), `1440p` (`6x` = `1536x1344`), `4K` (`9x` =
      `2304x2016`), and `8K` (`19x` = `4864x4256` via `direct3d11` GPU offscreen
      render target; `1080p`/`1440p`/`4K` also verified on physical output).
    - Optional **`8:7` PAR** correction (`64:49 ≈ 1.3061` DAR) keeping strictly
      integer vertical scanline counts (`0` vertical mismatches; DAR error
      `0.0244%` at 1080p/1440p, `0.0054%` at 4K, `0.0026%` at 8K).
    - Cross-resolution deterministic regression invariance: `1080p`, `1440p`,
      `4K`, and `8K` captures (`1:1` and `8:7`) reconstruct the exact same
      `256x224` SHA-256 hash per scene/tick.
    - Three original procedural scenes (`Calibration`, `Grid`, and `Motion`
      with sweeping 4px tear-test bar, 1px scroll stripes/checkerboard, and
      tick parity badge) plus a built-in 5x7 bitmap font.
    - Resizable window, borderless and exclusive fullscreen (with target
      `--refresh-hz` selection and automatic desktop mode restoration),
      VSync interval control (`-1`/`0`/`1`/`2`), and BMP capture (live or
      offscreen `--offscreen-size`).
    - Monotonic integer-nanosecond fixed-timestep loop (`~60.0988 Hz` NTSC) with
      allocation-free rolling **P50/P95/P99** frametime metrics, 6-line
      diagnostic HUD overlay, and `--benchmark-json` export.
  - **Automated verification:** `Catch2 v3` + `CTest` suites (`tests/cpp/`),
    pixel-exact fidelity & benchmark tools (`tools/check_render_fidelity.py`,
    `tools/run_render_validation.py`), and Python 3.10+ stdlib guards/validators
    (`tools/`, `tests/`), all using synthetic/original fixtures only.
  - **Multi-agent interoperability ([ADR-0006](docs/decisions/ADR-0006-multi-agent-interoperability.md)):**
    `AGENTS.md` as single source of truth, lean `GEMINI.md` and `CLAUDE.md`
    entrypoints, all **11/11** planned canonical Agent Skills
    (`.agents/skills/`), deterministic symlink-free Claude Code adapters
    (`.claude/skills/`), conservative `.claude/settings.json` and
    `.codex/config.toml`, and universal [docs/HANDOFF.md](docs/HANDOFF.md).
  - **Not implemented (out of Classic scope / future `v0.2.0+`):** No lighting,
    no AI/ML upscaling, no generative filters, no mandatory CRT/scanline/bloom
    effects, and no ROM asset loader, core game execution, audio, or save
    persistence yet.

See [docs/STATUS.md](docs/STATUS.md), [docs/NEXT_TASKS.md](docs/NEXT_TASKS.md),
and [docs/testing/evidence-v0.1.0-D.md](docs/testing/evidence-v0.1.0-D.md).

## Validated Classic Rendering Summary (`v0.1.0-D`)

Measured on Windows x64 (`direct3d11`, `max_texture_size = 16384`,
`SDL_SCALEMODE_NEAREST = true`) with the staged Release binary via
`python tools/run_render_validation.py` (30 warmup frames discarded; full tables
and caveats in [evidence-v0.1.0-D.md](docs/testing/evidence-v0.1.0-D.md)):

| Target | `1:1` Scale & Viewport | `8:7` PAR Viewport (DAR err) | Validation Method |
| --- | --- | --- | --- |
| `1920x1080` (1080p) | `4x` (`448,92` `1024x896`) | `1170x896` (`0.0244%`) | Physical fullscreen + GPU offscreen (`0` blur/shimmer) |
| `2560x1440` (1440p) | `6x` (`512,48` `1536x1344`) | `1755x1344` (`0.0244%`) | Physical fullscreen + GPU offscreen (`0` blur/shimmer) |
| `3840x2160` (4K UHD) | `9x` (`768,72` `2304x2016`) | `2633x2016` (`0.0054%`) | Physical borderless/fullscreen + GPU offscreen (`0` blur/shimmer) |
| `7680x4320` (8K UHD) | `19x` (`1408,32` `4864x4256`) | `5559x4256` (`0.0026%`) | Real GPU offscreen render target (`0` blur/shimmer; panel caps at `4096x2160`) |

Selected steady-state Release frametime measurements (physical monitor):

| Mode | Refresh / VSync | FPS | P50 (ms) | P95 (ms) | P99 (ms) | Max (ms) | Spikes (`>1.5x`) |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Borderless `4K` `1:1` | `120 Hz` / `vs=1` | `120.0` | `8.33` | `8.40` | `8.50` | `8.50` | `0` |
| Borderless `4K` `8:7` | `120 Hz` / `vs=1` | `120.0` | `8.33` | `8.40` | `8.46` | `8.51` | `0` |
| Borderless `4K` `1:1` | `120 Hz` / `vs=2` | `60.0` | `16.66` | `16.87` | `16.91` | `16.91` | `0` |
| Borderless `4K` `1:1` | `120 Hz` / `vs=0` | `2566.1` | `0.38` | `0.45` | `0.59` | `0.74` | n/a |
| Fullscreen `1080p` | `60 Hz` / `vs=1` | `60.0` | `16.68` | `16.84` | `17.09` | `17.11` | `0` |
| Fullscreen `1440p` | `120 Hz` / `vs=1` | `120.0` | `8.34` | `8.41` | `8.55` | `8.58` | `0` |
| Fullscreen `4K` | `60 Hz` / `vs=1` | `60.0` | `16.66` | `16.78` | `16.85` | `16.88` | `0` |
| Fullscreen `4K` | `100 Hz` / `vs=1` | `100.0` | `10.00` | `10.08` | `10.24` | `10.26` | `0` |
| Fullscreen `4K` (`Motion`) | `120 Hz` / `vs=1` | `120.0` | `8.33` | `8.41` | `8.55` | `8.62` | `0` |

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
  core/           # C++20 stdlib only: fixed-width types, FrameClock, FrameMetrics, FrameRecorder
  presentation/   # Depends on core: viewport math, 256x224 Framebuffer, 5x7 font, 3 scenes, HUD
  platform/       # Depends on core + presentation + PRIVATE SDL3::SDL3: RAII host & offscreen target
  app/            # Entry point, CLI parsing, fixed-timestep loop & benchmark JSON writer
cmake/            # Warning and sanitizer CMake helpers
tests/
  cpp/            # Catch2 v3 + CTest native suites (unit + dummy-driver host tests)
  test_*.py       # Python unittest suites (synthetic fixtures only)
tools/            # Python guards/validators/sync/fidelity/benchmark + build_win64.ps1
.agents/skills/   # 11 canonical Agent Skills (single source of truth)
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

# Run reproducible 1080p-8K fidelity + live benchmark suite (outputs in git-ignored local/)
python tools/run_render_validation.py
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

- **Keys:** `WASD`/Arrows move crosshair, `Tab` cycle scene (`Calibration` /
  `Grid` / `Motion`), `P`/`Space` pause, `R` reset, `F1` toggle HUD, `F2` toggle
  aspect ratio (`1:1` / `8:7`), `F3` toggle VSync (`1` / `0`), `F10` cycle
  `Windowed`/`Borderless`/`Fullscreen`, `F11` toggle borderless fullscreen,
  `Alt+Enter` toggle exclusive fullscreen, `F12` capture BMP to git-ignored
  `local/evidence/`, `Esc` exit fullscreen or quit when windowed, `Q` quit.
- **CLI:** `--width`, `--height`, `--mode windowed|borderless|fullscreen`,
  `--refresh-hz <hz>`, `--aspect square|8:7`, `--scene calibration|grid|motion`,
  `--hud` / `--no-hud`, `--vsync` / `--no-vsync`,
  `--vsync-interval <-1|0|1|2>`, `--warmup-frames <n>`, `--max-frames <n>`,
  `--deterministic-ticks <n>`, `--offscreen-size <WxH>`, `--capture-bmp <path>`,
  `--benchmark-json <path>`, `--info-json`, `--version`, `--help`.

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

| Platform | Tier | Python Tooling & Guards | Native C++20 Build |
| --- | --- | --- | --- |
| Windows x64 | Tier 1 (Primary) | **Confirmed** (local + PR #1/#2 CI) | **Confirmed** (PR #2 CI `ffd4bd3` + local `direct3d11` 1080p–4K live & 8K offscreen) |
| Linux x64 | Tier 1 (Primary) | **Confirmed** (PR #1/#2 CI, Python 3.10 & 3.12) | **Confirmed** (PR #2 CI `ffd4bd3`, Debug ASan/UBSan + Release + CTest, `-Werror`) |
| macOS arm64 | Tier 2 (Secondary) | **Confirmed** (PR #1/#2 CI, Python 3.12) | **Confirmed** (PR #2 CI `ffd4bd3`, `macos-15`, Debug ASan/UBSan + Release + CTest, `-Werror`) |
| Linux arm64 | Tier 2 (Secondary) | Planned | Planned |

## Roadmap Summary

| Milestone | Focus | Status |
| --- | --- | --- |
| `v0.1.0-A` | Security guard, hardened `.gitignore`/`.gitattributes`, `verify_rom.py`, ADRs `0001`–`0002`, baseline governance | Completed (`94519a8`) |
| `v0.1.0-B` | Public repo docs, `MIT` license, candidate audit, `ADR-0003`–`0004`, CI workflow, link/skill validators, Agent Skills | Completed (PR #1, `3a64b13`) |
| `v0.1.0-C` | C++20/SDL3 native runtime, `ADR-0002` pixel-perfect demo (up to 4K), `Catch2` tests, multi-agent interop, 3-OS CI | Completed (PR #2, `ffd4bd3`) |
| `v0.1.0-D` | Classic rendering validation (1080p–8K, `8:7` PAR, refresh/VSync, P50/P95/P99, `Motion` scene, 11/11 skills) | Completed locally (`feat/v0.1.0-d-classic-rendering-validation`) |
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
