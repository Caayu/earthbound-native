# EarthBound Native

[![CI](https://github.com/Caayu/earthbound-native/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Caayu/earthbound-native/actions/workflows/ci.yml)

A desktop application for playing locally supplied SNES software and studying
static translation of small, original 65C816 programs. No ROMs, firmware or
proprietary game assets are included.

## Current Status

**v0.3.0 SNES Runtime Integration** is verified locally on Windows x64.
Double-click `earthbound-native.exe` to select a trusted, legally obtained
`.sfc` or `.smc` file. You can also drop it onto the executable or use
`earthbound-native.exe --rom "C:\Homebrew\Example.sfc"`.
**Cartridge RAM is volatile. Progress is lost when the player exits.**

[Player guide and controls](docs/PLAY.md) · [Build](#run-the-demo) ·
[Verification](docs/testing/evidence-v0.3.0.md) · [Status](docs/STATUS.md)

- The x64 application runs natively. Its [LakeSnes adapter](src/snes/runtime.cpp)
  interprets the cartridge CPU and connects the bus, PPU, audio and controller.
  The region selects a fixed NTSC or PAL step independent of display refresh.
- Classic presents 256×224 or 256×239 logical dots, retaining two horizontal
  samples and both interlaced fields. Scaling uses nearest-neighbor sampling
  and integer scanline heights, with optional 8:7 pixel aspect correction.
- Standard LoROM, HiROM and ExHiROM are supported within the limits in the
  [guide](docs/PLAY.md). Special chips and nonstandard audio initialization
  may prevent startup. No retail game compatibility is claimed.
- The separate experimental `--scene native` runs the statically translated
  synthetic series from v0.2.0. The grid, calibration, motion and native
  scenes support HUD, BMP capture and benchmark JSON without a cartridge.

**Known issue [BUG-015](docs/BUG_REGISTRY.md#bug-015)** — At 3840×2160 in
exclusive fullscreen on the tested Windows host, SDL reported 75 Hz and VSync 1
while the median frame time was about 10 ms instead of 13.33 ms. The 60, 100
and 120 Hz modes tracked their targets on that display.

## Static translation and limits

CMake runs [translate.py](tools/translate.py) on the [series listing](programs/series.txt).
The decoder reads pairs of hexadecimal digits separated by spaces or newlines.
A semicolon starts a comment. Absolute operands are little-endian. Each listing
has a lowercase alphanumeric stem starting with a letter. The translator emits
a separate `run_<stem>` function in `ebn::cpu`. Inspect
`build/<preset>/src/core/series.generated.cpp` after building. The compiler
turns operations and conditional jumps directly into host code.

| Opcode | Form | Effect in the fixed profile |
| --- | --- | --- |
| A9, A2 | LDA, LDX immediate | Load one byte and set N, Z |
| AD | LDA absolute | Read RAM and set N, Z |
| 9D | STA absolute,X | Write A to RAM at base + X |
| 18 | CLC | Clear carry |
| 6D | ADC absolute | Add RAM and carry to A, set N, V, Z, C |
| CA | DEX | Decrement X modulo 256, set N, Z |
| D0 | BNE relative | Add a signed byte to the next PC when Z is clear |
| DB | STP | Return with PC just past STP |

The [demo](src/core/series.cpp) puts 7 at `$2000`. Six loop iterations write
7, 14, 21, 28, 35 and 42 to `$2106` through `$2101` in descending order.
After reloading the last byte and stopping, A is `$2A` (42 decimal), PC is
`$8012`, X and Y are zero and all four flags are clear. The host checks this
state, the six writes and the 34-instruction count before showing the scene.
The chart displays decimal sums with hexadecimal addresses and registers.

- The [CPU model](src/core/cpu.hpp) exposes only A, X, Y, PC and N/V/Z/C.
  It fixes native mode, 8-bit operands (M=X=1), binary addition and bank zero.
  The 64 KiB data array is separate from immutable code. Indexed store bases
  above `$FF00` are rejected because some X values could cross banks.
- Every call starts at `$8000` with caller-supplied registers and RAM. A budget
  counts instructions including STP. Exhaustion reports the first unexecuted
  PC. Calls cannot resume there. The model omits cycle timing, bus behavior,
  interrupts, stack, device I/O and self-modification.
- Code must decode linearly to a single final STP. Invalid targets, trailing
  bytes, truncation and unsupported opcodes stop translation. For example,
  `A9 22 22 DB` fails at `$8002` with opcode `$22`. Only the build reads these listings.
  See the [design decision](docs/decisions/ADR-0007-static-translation.md).

To try another original listing, add a text file alongside the
[branch test](tests/cpp/branch.txt), register it with
`ebn_translate(ebn_unit_tests name.txt)` in [CTest setup](tests/cpp/CMakeLists.txt)
and call `run_name` from a [test](tests/cpp/test_cpu.cpp) with a reference
state. Rebuild to regenerate and compile it.

## Validated Classic Rendering Summary (`v0.1.0-D`)

Measured on Windows x64 (`direct3d11`, `max_texture_size = 16384`,
`SDL_SCALEMODE_NEAREST = true`) with the `0.1.0-d` Release binary via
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

- **Provenance:** The host is original. The external interpreter is [audited](docs/audit/2026-12-17-snes-cores.md). Local reference clones under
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
programs/         # Original 65C816 hex listings
src/
  core/           # C++20 stdlib only: CPU, RAM, generated programs and timing
  presentation/   # Depends on core: viewport math, 256x224 Framebuffer, 5x7 font, 4 scenes, HUD
  snes/           # Bounded cartridge loader and LakeSnes adapter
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
docs/             # ADRs (0001..0008), audits, testing evidence, STATUS, NEXT_TASKS, HANDOFF
```

## Requirements

- **Repository tooling & guards:** Git (with POSIX `/bin/sh` for hooks;
  included with Git for Windows) and Python 3.10+ (stdlib only).
- **Native C++20 build:**
  - CMake `3.22+`, Ninja, a C11 compiler and Python 3.10+. The initial build
    of each preset downloads [pinned LakeSnes sources](docs/decisions/ADR-0008-snes-runtime.md)
    from GitHub and verifies their digest before compilation.
  - C++20 compiler: MSVC v143+ (Visual Studio 2022 or newer) on Windows x64,
    GCC 12+ / Clang 16+ on Linux, or Apple Clang 15+ on macOS.
  - `vcpkg` (standalone `VCPKG_ROOT` or Visual Studio's bundled `VC\vcpkg`) for
    pinned manifest mode, or system-installed `SDL3` + `Catch2 v3` CMake
    packages (`system-debug` / `system-release` presets).

## Setup & Native Build

### Clone and Enable Git Hooks

```powershell
git clone https://github.com/Caayu/earthbound-native.git
cd earthbound-native
python tools/install_hooks.py
python tools/install_hooks.py --check
```

### Run the Demo

Start in the repository root with a graphical desktop. The experimental demo opens a
1280×720 window with the native result and a green `PASSED` indicator. Press `Tab`
to change scenes, `F1` to toggle the overlay and `Q` to quit. Append
`--max-frames 120` to the launch command for a test that exits automatically.

**Windows x64 (PowerShell)**

The build script sets up MSVC, locates vcpkg and stages the executable,
SDL3 DLL, player guide, license files and checksums in `dist\v0.3.0-win64`.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Release -WarningsAsErrors -Test -Stage -StageDir dist/v0.3.0-win64
.\dist\v0.3.0-win64\earthbound-native.exe --version
.\dist\v0.3.0-win64\earthbound-native.exe
.\dist\v0.3.0-win64\earthbound-native.exe --scene native
```

Expect `EarthBound Native 0.3.0` from `--version`. Use `--benchmark-native`
for a headless timing run with a verified checksum. To repeat the Windows
validation sweep, run `python tools/run_render_validation.py`.
This includes fullscreen display mode changes. Add `--skip-live` for offscreen
checks only.

**Linux x64 and macOS arm64 (shell)**

Set `VCPKG_ROOT` to a bootstrapped vcpkg checkout and install Ninja and
pkg-config. For Linux, see the [CI workflow](.github/workflows/ci.yml) for
the X11, Wayland and EGL development packages. Use a desktop session with
`SDL_VIDEODRIVER` unset for the interactive demo.

```sh
preset=linux-release
if [ "$(uname -s)" = Darwin ]; then preset=macos-release; fi
cmake --preset "$preset" -DEBN_WARNINGS_AS_ERRORS=ON
cmake --build --preset "$preset"
ctest --preset "$preset" --output-on-failure
"./build/$preset/src/app/earthbound-native" --scene native
```

### Demo Controls & CLI Flags

- **Keys:** `WASD`/Arrows move crosshair, `Tab` cycle scene (`Native` / `Calibration` /
  `Grid` / `Motion`), `P`/`Space` pause, `R` reset, `F1` toggle HUD, `F2` toggle
  aspect ratio (`1:1` / `8:7`), `F3` toggle VSync (`1` / `0`), `F10` cycle
  `Windowed`/`Borderless`/`Fullscreen`, `F11` toggle borderless fullscreen,
  `Alt+Enter` toggle exclusive fullscreen, `F12` capture BMP to git-ignored
  `local/evidence/`, `Esc` exit fullscreen or quit when windowed, `Q` quit.
- **CLI:** `--width`, `--height`, `--mode windowed|borderless|fullscreen`,
  `--refresh-hz <hz>`, `--aspect square|8:7`, `--scene native|calibration|grid|motion`,
  `--hud` / `--no-hud`, `--vsync` / `--no-vsync`,
  `--vsync-interval <-1|0|1|2>`, `--warmup-frames <n>`, `--max-frames <n>`,
  `--deterministic-ticks <n>`, `--offscreen-size <WxH>`, `--capture-bmp <path>`,
  `--benchmark-json <path>`, `--benchmark-native`, `--info-json`, `--version`, `--help`.

### Repository Guards & Python Tests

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
| Windows x64 | Tier 1 (Primary) | Python 3.12 | Debug + Release, local Direct3D 11 through 4K live and 8K offscreen |
| Linux x64 | Tier 1 (Primary) | Python 3.10 and 3.12 | Debug with ASan/UBSan + Release |
| macOS arm64 | Tier 2 (Secondary) | Python 3.12 | `macos-15`, Debug with ASan/UBSan + Release |
| Linux arm64 | Tier 2 (Secondary) | Planned | Planned |

The table describes the CI configuration. The [six successful jobs](https://github.com/Caayu/earthbound-native/actions/runs/50184449009)
cover v0.2.0. Verification of the v0.3.0 player is local to Windows x64.

## Roadmap Summary

| Milestone | Focus | Status |
| --- | --- | --- |
| `v0.1.0-A` | Security guard, hardened `.gitignore`/`.gitattributes`, `verify_rom.py`, ADRs `0001`–`0002`, baseline governance | Completed (`94519a8`) |
| `v0.1.0-B` | Public repo docs, `MIT` license, candidate audit, `ADR-0003`–`0004`, CI workflow, link/skill validators, Agent Skills | Completed (PR #1, `3a64b13`) |
| `v0.1.0-C` | C++20/SDL3 native runtime, `ADR-0002` pixel-perfect demo (up to 4K), `Catch2` tests, multi-agent interop, 3-OS CI | Completed (PR #2, `ffd4bd3`) |
| `v0.1.0-D` | Classic rendering validation (1080p–8K, `8:7` PAR, refresh/VSync, P50/P95/P99, `Motion` scene, 11/11 skills) | Completed ([PR #3](https://github.com/Caayu/earthbound-native/pull/3)) |
| `v0.2.0` | Static 65C816 translation, synthetic programs, native demo and benchmark | Completed with [CI](docs/testing/evidence-v0.2.0.md) |
| `v0.3.0` | SNES compatibility player, controller, audio, Classic and homebrew tests | [Windows x64](docs/testing/evidence-v0.3.0.md) |

## Proprietary Assets Policy & Licensing

- **Zero proprietary content is included or distributed.** Do not commit, upload
  in issues/PRs, or link to ROMs, patches, saves, save states, dumps, sprites,
  or screenshots of the original game.
- Original code, scripts, and documentation are licensed under the **MIT
  License** ([LICENSE](LICENSE), [ADR-0004](docs/decisions/ADR-0004-repository-license.md)).
- External native dependencies ([LakeSnes](docs/decisions/ADR-0008-snes-runtime.md), `SDL3` `3.4.16#1` and test-only `Catch2`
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
