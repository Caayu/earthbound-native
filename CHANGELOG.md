# Changelog

All notable changes to `earthbound-native` are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
Milestone identifiers track verified repository checkpoints; Git tags are
created only when explicitly released.

## [Unreleased]

### SNES Runtime Integration (v0.3.0)

- Added a file picker, local cartridge loading, LakeSnes interpretation,
  Classic presentation, NTSC/PAL pacing, keyboard and gamepad input and
  audio playback. Cartridge RAM lasts for one session.
- Added [original homebrew tests](tests/snes_player.py) and bundled the
  [player guide](docs/PLAY.md) and LakeSnes license with the Windows build.
- Launch without arguments for the picker. Use `--scene native` for the
  experimental static translation demo.

### Native Execution Research (v0.2.0, [CI complete](docs/testing/evidence-v0.2.0.md))

- Build-time 65C816 to C++20 translation for nine instruction forms, bounded
  execution and diagnostics for invalid synthetic programs.
- Native SDL3 scene with a reference comparison, CPU microbenchmark, generated
  Catch2 fixtures and headless CTest coverage in the three native CI jobs.
- The native scene displays the compiled series. Tab cycles through the
  earlier scenes. Building now requires Python 3.10+.
- [Windows verification](docs/testing/evidence-v0.2.0.md) includes 21 offscreen
  checks. The existing 75 Hz fullscreen issue remains open.

## [v0.1.0] — 2026-12-17

- Consolidated milestones A–D into the standalone Classic rendering demo.
  The CLI and window title now report `0.1.0`, matching CMake and vcpkg.
- Added [build and launch instructions](README.md#run-the-demo) and
  [verification results](docs/testing/evidence-v0.1.0-D.md) for [PR #3](https://github.com/Caayu/earthbound-native/pull/3).
- **Known issue [BUG-015](docs/BUG_REGISTRY.md#bug-015)** — On the Windows
  test host, exclusive 4K at 75 Hz with VSync 1 showed a median frame time
  near 10 ms even after a 60-frame warmup. The cause remains open.

### Added (`v0.1.0-D` — Classic Rendering Validation)

- Frametime percentile telemetry in `src/core/clock.{hpp,cpp}`: allocation-free
  512-frame rolling ring buffer in `FrameMetrics`, `compute_percentiles`
  (nearest-rank `P50`, `P95`, `P99`, jitter, and `over_budget_count`), and
  pre-reserved `FrameRecorder` with warmup exclusion.
- `aspect_ratio_error()` in `src/presentation/viewport.{hpp,cpp}` and 8K
  (`7680x4320`, `19x` = `4864x4256` `1:1` / `5559x4256` `8:7` PAR) coverage.
- `SceneKind::Motion` procedural tear/shimmer/blur test scene (sweeping 4px
  vertical tear bar at `2 px/tick`, scrolling 1px stripes and checkerboard,
  tick counter, and parity indicator), enumerable 39-color `scene_palette()`,
  and 6-line diagnostic HUD displaying `P50/P95/P99`, refresh rate, and VSync
  interval.
- `WindowHost` extensions: `--refresh-hz` fullscreen mode selection with
  explicit desktop-mode restoration on exit, `--vsync-interval <-1|0|1|2>`
  (`F3` interactive toggle), `display_refresh_hz()`, `max_texture_size()`,
  `verify_nearest_scale_mode()`, `render_offscreen_bmp()` (`SDL_TEXTUREACCESS_TARGET`
  up to `max_texture_size`), and CLI `--offscreen-size`, `--deterministic-ticks`,
  `--warmup-frames`, `--benchmark-json`, and `--info-json`.
- Reproducible validation tools (Python 3.10+ stdlib only):
  `tools/check_render_fidelity.py`, `tools/run_render_validation.py`, and
  synthetic tests `tests/test_render_fidelity.py`.
- Final two workspace Agent Skills (`performance-engineering` and
  `fidelity-testing`, synced to `.claude/skills/`, bringing all 11/11 planned
  skills active).

### Fixed (`v0.1.0-D`)

- Added the `@` glyph to the original 5x7 bitmap font (`src/presentation/bitmap_font.cpp`)
  so `OUT WxH@HZ` renders cleanly in the diagnostic HUD.
- Replaced per-pixel Catch2 `REQUIRE` assertions inside the 3-scene palette
  purity loop with a single boolean assertion in `tests/cpp/test_demo_scene.cpp`.

### Added (`v0.1.0-C` — Merged to `main` via PR #2, `ffd4bd3`)

- [ADR-0005](docs/decisions/ADR-0005-native-dependencies-and-vcpkg-baseline.md)
  and updated [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) pinning `vcpkg`
  Git registry baseline `6ade29bbd5a4c7e99439ec52adbc63c073953a57`, `SDL3`
  `3.4.16#1` (`Zlib AND MIT AND Apache-2.0 AND BSD-3-Clause`, `ibus`/`dbus`
  excluded on Linux), and test-only `Catch2` `3.16.0` (`BSL-1.0`).
- Native build configuration: `CMakeLists.txt` (ISO C++20, in-source build
  rejection), `CMakePresets.json` (CMake 3.22+, Ninja, `win64-*`, `linux-*`,
  `macos-*`, `system-*`), `cmake/CompilerWarnings.cmake`,
  `cmake/Sanitizers.cmake`, `vcpkg.json`, and `vcpkg-configuration.json`.
- Acyclic C++20 runtime modules under `src/`: `core` (fixed-width types,
  monotonic integer-nanosecond `FrameClock`, `FrameMetrics`), `presentation`
  (`compute_viewport` integer scaling + optional `8:7` PAR + 4K support,
  coordinate conversions, `256x224` `ARGB8888` `Framebuffer`, original 5x7
  bitmap font, `Calibration`/`Grid` procedural scenes, diagnostic HUD),
  `platform` (RAII `SDL3` host encapsulated behind Pimpl, resizable window,
  `Windowed`/`Borderless`/`ExclusiveFullscreen`, nearest-neighbor
  `SDL_Renderer`, BMP capture), and `app` (`earthbound-native` CLI &
  fixed-timestep game loop).
- `Catch2 v3` + `CTest` test suites under `tests/cpp/` (`ebn_unit_tests` and
  `SDL_VIDEODRIVER=dummy` `ebn_host_tests`) covering viewport math, integer
  scaling, coordinate round-trips, timing, scene rendering, resizing, and
  subsystem lifecycle.
- `tools/build_win64.ps1` (pure ASCII, LF, PowerShell 5.1) for reproducible
  Windows x64 configure, build, test, git-ignored Release staging
  (`dist/win64-release/` with `SDL3.dll`, legal notices, and `SHA256SUMS.txt`),
  and launch.
- Five canonical `v0.1.0-C` Agent Skills (`cpp-engineering`, `native-build`,
  `pixel-rendering`, `platform-portability`, `release-engineering`; 9 total).
- Multi-agent interoperability for Gemini / Antigravity CLI, Claude Code, and
  OpenAI Codex ([ADR-0006](docs/decisions/ADR-0006-multi-agent-interoperability.md)):
  `CLAUDE.md` (`@AGENTS.md`), updated `GEMINI.md` and `AGENTS.md`,
  `docs/HANDOFF.md`, `tools/sync_agent_skills.py`, symlink-free synced
  `.claude/skills/`, conservative `.claude/settings.json` and
  `.codex/config.toml`, and extended `tools/check_skills.py` +
  `tests/test_check_skills.py`.
- Native C++20 matrix job (`windows-latest`, `ubuntu-latest`, `macos-latest`) in
  `.github/workflows/ci.yml` alongside Python guards and skill-sync check.

### Changed (`v0.1.0-C`)

- Removed `feat/**` from `push.branches` in `.github/workflows/ci.yml` so pull
  requests no longer trigger duplicate simultaneous runs.
- Updated `.gitignore` (`vcpkg_installed/`, `.claude/settings.local.json`,
  `CLAUDE.local.md`, `AGENTS.override.md`, `.gemini/settings.local.json`),
  `.gitattributes` (C/C++/CMake/PS1/TOML LF), `.editorconfig`, `README.md`, and
  `docs/testing/README.md`.

### Added (`v0.1.0-B` — Merged to `main` via PR #1, `3a64b13`)

- `README.md` with project overview, honest current status, planned features,
  high-level architecture, setup and test instructions, confirmed vs. planned
  platform table, roadmap summary, proprietary assets policy, licensing summary,
  real CI badge, and non-affiliation disclaimer.
- Public repository governance files: `LICENSE` (`MIT`, original works only),
  `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md`, `.editorconfig`, GitHub
  issue forms (`.github/ISSUE_TEMPLATE/{bug_report,feature_request,config}.yml`),
  and `.github/PULL_REQUEST_TEMPLATE.md`.
- Complete licensing and provenance audit of all five local git-ignored
  reference clones under `candidates/` in
  [docs/audit/2026-12-17-candidate-audit.md](docs/audit/2026-12-17-candidate-audit.md)
  (zero candidates incorporated).
- [ADR-0003](docs/decisions/ADR-0003-technical-foundation-and-cpp-architecture.md)
  defining the C++20 standard, compiler toolchains, CMake 3.22+/Ninja build
  system, dependency management, testing strategy, future module layout,
  cross-platform strategy, and graphics backend selection criteria.
- [ADR-0004](docs/decisions/ADR-0004-repository-license.md) recording adoption
  of the `MIT` license strictly for original authored works.
- `--tracked` mode in `tools/check_staged.py` to inspect all tracked Git index
  blobs, `.githooks/*` executable mode (`100755`), LF enforcement, `.gitignore`
  compliance, and presence of required protection files.
- `tools/check_docs_links.py` and `tests/test_check_docs_links.py` for internal
  Markdown link and GitHub-style heading anchor validation.
- `tools/check_skills.py` and `tests/test_check_skills.py` for workspace Agent
  Skills layout, frontmatter, and `GEMINI.md` index validation.
- GitHub Actions CI workflow (`.github/workflows/ci.yml`) covering Ubuntu
  (Python 3.10 and 3.12), Windows (Python 3.12), and macOS (Python 3.12).
- Workspace Agent Skills infrastructure under `.agents/skills/` with four active
  skills (`project-continuity`, `dependency-compliance`, `quality-gates`,
  `github-maintenance`), documented selection strategy in `GEMINI.md`, and the
  11-skill schedule (4 active, 7 deferred) in `docs/ROADMAP.md`.

### Changed (`v0.1.0-B`)

- Expanded LF enforcement in `.gitattributes` to explicitly cover `*.yml`,
  `*.yaml`, `.editorconfig`, and `LICENSE`, aligned with `tools/check_staged.py`.
- Updated `THIRD_PARTY_NOTICES.md`, `docs/decisions/README.md`,
  `docs/testing/README.md`, `docs/ROADMAP.md`, `docs/STATUS.md`, and
  `docs/NEXT_TASKS.md` for `v0.1.0-B`.

### Fixed (`v0.1.0-B`)

- Set executable permission (`chmod 0o755`) on the temporary `.githooks/pre-commit`
  file in `tests/test_repo_security.py::_init_temp_repo` (and copied
  `tools/install_hooks.py`) so hook end-to-end tests execute on POSIX CI runners
  (`BUG-014`).

## [0.1.0-A] - 2026-12-17

### Added

- Versioned fail-closed pre-commit guard (`.githooks/pre-commit`,
  `tools/check_staged.py`, `tools/install_hooks.py`) and synthetic security test
  suite (`tests/test_repo_security.py`).
- `.gitattributes` enforcing LF line endings.
- Synthetic test suite for `tools/verify_rom.py` (`tests/test_verify_rom.py`).
- Agent rules (`AGENTS.md`, `GEMINI.md`), `THIRD_PARTY_NOTICES.md`, governance
  docs (`docs/STATUS.md`, `docs/NEXT_TASKS.md`, `docs/ROADMAP.md`,
  `docs/BUG_REGISTRY.md`, `docs/testing/README.md`,
  `docs/testing/evidence-v0.1.0-A.md`), initial audit log, and
  [ADR-0001](docs/decisions/ADR-0001-repository-security-and-pre-commit.md) /
  [ADR-0002](docs/decisions/ADR-0002-initial-graphics-direction.md).

### Fixed

- Hardened `.gitignore` with case-insensitive extension classes and unanchored
  nested-directory rules (`BUG-011`–`BUG-013`).
- Resolved `tools/verify_rom.py` header parsing (`0xFFEE` native IRQ vector),
  `rom_size_kb` key naming, bounds safety, extended-header gating, checksum
  mirroring, copier-header detection, JSON schema/exit codes `0`–`5`, and
  `--emit-normalized` safety checks (`BUG-001`–`BUG-010`).
