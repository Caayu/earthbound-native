# Verification Evidence — `v0.1.0-C`

- **Date:** 2026-12-17
- **Branch:** `feat/v0.1.0-c-native-runtime` (branched from `main` at `3a64b13`; local only, **not pushed**)
- **Prior milestone closeout:** `v0.1.0-B` merged via PR #1 (`https://github.com/Caayu/earthbound-native/pull/1`) into `main` at `3a64b13` (8/8 checks passed across `push` run `50154228050` and `pull_request` run `50154279701` after rerunning one transient GitHub `macos-latest` runner-acquisition timeout `154659885464`; rerun job `154670320430` passed in `14s`; GitHub `licenseInfo` confirmed `mit`).
- **Environment:** Windows (PowerShell 5.1), native `3840x2160` 120 Hz display (200% DPI scaling), Visual Studio 18 Community (`MSVC 14.52.37025`, `cl 19.52.37029` x64), bundled `vcpkg` (`2026-09-26-51bf87ca6e9bf3e622d84ff323bd202ab1ca0c0b`), CMake `4.3.4`, Ninja `1.13.2`, Python `3.15.2` (stdlib only), Git `2.52.0.windows.1`.

## Executed Checks

| # | Command | Exit Code | Result Summary |
| --- | --- | --- | --- |
| 1 | `gh pr checks 1` (PR #1, commit `6b73db5`) | `0` | 8/8 passed: `ubuntu-latest` Py 3.10 (`14s`/`13s`), `ubuntu-latest` Py 3.12 (`13s`/`13s`), `windows-latest` Py 3.12 (`40s`/`47s`), `macos-latest` Py 3.12 (`21s`/`14s`). |
| 2 | `tools/build_win64.ps1 -Config Debug -WarningsAsErrors -Test` (final run with `-SkipConfigure -Test` after polish) | `0` | 0 warnings (`/W4 /permissive- /utf-8 /EHsc /WX`); `ctest --preset win64-debug`: **17/17 passed** in `0.56s` (`16` `ebn_unit_tests` + `1` `SDL_VIDEODRIVER=dummy` `ebn_host_tests`). |
| 3 | `tools/build_win64.ps1 -Config Release -WarningsAsErrors -Test -Stage` (final run with `-SkipConfigure -Test -Stage` after polish) | `0` | 0 warnings (`/WX`); `ctest --preset win64-release`: **17/17 passed** in `0.52s`; staged `dist/win64-release/` (`earthbound-native.exe` `82,944` bytes, `SDL3.dll`, `LICENSE`, `THIRD_PARTY_NOTICES.md`, `licenses/sdl3-copyright.txt`, `SHA256SUMS.txt`). |
| 4 | `cmake -S <tmp> -B <tmp>` (in-source build check on `CMakeLists.txt` copy) | `1` | Rejected with `In-source builds are forbidden (ADR-0003).` |
| 5 | `earthbound-native.exe --version`, `--help`, `--bogus` | `0`, `0`, `2` | Prints `EarthBound Native 0.1.0-c`, help text, and rejects unknown flag with exit `2`. |
| 6 | Live window captures (5 runs, `direct3d11`, no `SDL_VIDEODRIVER=dummy`) | `0` (all 5) | Saved to git-ignored `local/evidence/01..05.{bmp,png}`: 720p `Calibration` (`1280x720`, `3x`), 720p `Grid` (`1280x720`, `3x`), 720p `8:7` PAR `--no-hud`, native 4K `Borderless` (`3840x2160`, `9x`), native 4K `Fullscreen` (`3840x2160`, `9x`). |
| 7 | Inline Python BMP pixel-exactness check (720p & native 4K) | `0` | Verified all 4 unobstructed corner markers (`RGB(240,84,84)`, `(72,208,128)`, `(82,168,248)`, `(248,204,72)`), exact pillarbox margin `(6,8,12)` outside HUD, and uniform `9x9` nearest-neighbor blocks `{(232,238,248)}` / `{(14,18,28)}` at `3840x2160` (`VP 768,72 2304x2016`). |
| 8 | Live Win32 `MoveWindow`, `F11` borderless, `Esc` restore, `CloseMainWindow` | `0` | Confirmed visible `SDL_app` window resized dynamically, toggled to borderless fullscreen and restored, and exited cleanly with `exitCode=0`. |
| 9 | Inline Python `SHA256SUMS.txt` & header-isolation check | `0` | All 5 staged files matched SHA-256 (`earthbound-native.exe`: `73535f08e5d2b7e8b5b973ec1eba7123378db28882a83eb146056c0b837029dd`); zero `<SDL3/>`, `<windows.h>`, or `<unistd.h>` includes outside `src/platform/*.cpp`. |
| 10 | `python tools/install_hooks.py --check` | `0` | `OK: core.hooksPath is configured to '.githooks'.` |
| 11 | `python tools/check_staged.py --tracked --repo-root . --json` (on `8a63f47`, re-run on closeout) | `0` | `96/96` tracked blobs passed, `violation_count: 0` (re-checked after adding closeout files below). |
| 12 | `python tools/sync_agent_skills.py --repo-root . --check` | `0` | `9/9` skills in sync across `.claude/skills/` with zero symlinks or drift. |
| 13 | `python tools/check_skills.py --repo-root .` | `0` | `9/9` canonical skills validated plus `AGENTS.md`, `CLAUDE.md`, `GEMINI.md`, `docs/HANDOFF.md`, adapter sync, `.claude/settings.json`, and `.codex/config.toml`. |
| 14 | `python -m unittest discover -s tests -v` | `0` | `Ran 25 tests in 21.507s — OK` (synthetic fixtures only). |
| 15 | `python tools/verify_rom.py` & `git check-ignore -v` | `0` | `EarthBound (USA).sfc` (`3,145,728` bytes, `SNES Checksum 0x4048`, `Matches Expected: PASS`, untouched); ROM, `candidates/`, `build/`, `dist/win64-release/`, and `local/evidence/` all matched `.gitignore`. |
| 16 | `codex debug prompt-input "ping"` (`codex-cli 0.178.0`) | `0` | Zero stderr warnings with `.codex/config.toml`; `AGENTS.md` loaded (`HANDOFF.md` referenced) and `9/9` skills discovered natively from `.agents/skills/`. |
| 17 | `claude --setting-sources project --settings .claude/settings.json agents --json` (`claude 2.1.352`) | `0` | Offline CLI accepted `.claude/settings.json` with zero parse errors (see Limitations below). |
| 18 | Inline Python YAML/LF sanity check on `.github/workflows/ci.yml` | `0` | Valid UTF-8, LF only, no tabs, trailing newline. |
| 19 | `python tools/check_docs_links.py --repo-root .` | `0` | Executed after writing this evidence file and `docs/HANDOFF.md` (verified on final closeout commit). |

## Defects Caught & Resolved During `v0.1.0-C`

1. **`framebuffer_to_drawable_rect` floor rounding under `Par8x7`:** Caught by `test_coordinates.cpp` (`1036/1037` assertions). Switched from floor division to ceiling division `(fb * dst + src - 1) / src` (with downscale clamping) so `drawable_to_framebuffer` round-trips cleanly across every pixel under both `Square1x1` and `Par8x7`.
2. **`test_timing.cpp` sanitized `max_steps_per_frame = 1`:** Caught `3600 != 3605` over 60s of NTSC catch-up. Split sanitization verification from the default `FrameClock{}` 60s pacing check.
3. **Visual polish from real-window inspection:** Adjusted `hud_scale` in `src/platform/host.cpp` to fit cleanly inside the left pillarbox at 720p/1440p/4K (unobstructed top-left corner marker), widened HUD renderer field from `%.8s` to `%.10s` (`DIRECT3D11`), sharpened the `'V'` glyph, and drew the `Grid` crosshair behind the center title badge.

## Agent Skills & Multi-Agent Verification Matrix

| CLI / Tool | Version Observed | Global Config Modified? | Verification Status |
| --- | --- | --- | --- |
| Antigravity CLI (`agy`) | `1.6.0` | No | **Live verified:** natively discovered all 9/9 canonical skills in `.agents/skills/*/SKILL.md` with progressive disclosure (metadata only injected until read). |
| OpenAI Codex (`codex-cli`) | `0.178.0` | No | **Live verified (offline prompt render):** `codex debug prompt-input` exited `0`, loaded `AGENTS.md`, and discovered 9/9 skills from `.agents/skills/` with `.codex/config.toml` present. |
| Standalone Gemini CLI (`@google/gemini-cli`) | `0.23.0` | No | **Fallback verified:** `0.23.0` lacks a native `SKILL.md` scanner (verified in `v0.1.0-B`); `GEMINI.md` indexes all 9 skills and passes `check_skills.py`. Modern upstream releases support `.agents/skills/` natively. |
| Claude Code (`claude`) | `2.1.352` | No | **Configured & statically verified:** `CLAUDE.md` (`@AGENTS.md`), 9/9 symlink-free `.claude/skills/*/SKILL.md` adapters, and `.claude/settings.json` passed `sync_agent_skills --check`, `check_skills.py`, and `--settings` CLI invocation (`exit 0`). A live authenticated LLM turn was **not** run to avoid spending external API quota. |

Skills actively used during `v0.1.0-C`: `project-continuity`, `github-maintenance`, `dependency-compliance`, `quality-gates`, `cpp-engineering`, `native-build`, `pixel-rendering`, `platform-portability`, and `release-engineering` (9/9 implemented; 2 deferred for `v0.2.0+`: `performance-engineering`, `fidelity-testing`).

## Known Limitations

1. **Remote `v0.1.0-C` CI not yet executed:** `feat/v0.1.0-c-native-runtime` has not been pushed; the new `native` matrix (`windows-latest`, `ubuntu-latest`, `macos-latest`) in `.github/workflows/ci.yml` will execute once pushed/opened as a PR.
2. **Linux x64 & macOS arm64 native builds:** Configured in `CMakePresets.json` and `.github/workflows/ci.yml` (`-Wconversion -Wsign-conversion -Werror` and ASan/UBSan in Debug), awaiting remote CI execution.
3. **Claude Code live LLM turn:** Not executed locally to avoid incurring external API usage; confirm `/skill-name` discovery and `@AGENTS.md` import on the first interactive Claude Code session.
