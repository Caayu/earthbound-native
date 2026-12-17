# Changelog

All notable changes to `earthbound-native` are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
Milestone identifiers track verified repository checkpoints; Git tags are
created only when explicitly released.

## [Unreleased]

### Added (`v0.1.0-C` — Native Runtime Foundation)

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
