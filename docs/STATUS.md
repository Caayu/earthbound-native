# Project Status

> **Last updated:** 2026-12-17  
> **Active milestone:** `v0.1.0-C` — Native Runtime Foundation *(Completed locally — awaiting push/PR approval)*  
> **Overall status:** Ready for review — all `v0.1.0-C` blocks (including C++20/SDL3 executable, live 720p/4K validation, 5 new skills, and Gemini/Claude Code/Codex interop) completed on `feat/v0.1.0-c-native-runtime`; **do not advance to `v0.1.0-D`** without explicit user approval  
> **Branch:** `feat/v0.1.0-c-native-runtime` (branched from `main` at `3a64b13`; local only, **no push performed**)  
> **Approved repository license:** `MIT` (exclusively for original code, tools, and docs; copyright holder `Caayu`; GitHub `licenseInfo` confirmed `mit`)

## Block Checkpoint (`v0.1.0-C`)

| Block | Scope | Status | Commit / Verification |
| --- | --- | --- | --- |
| 0 | Push `v0.1.0-B`, PR #1, pass all 8 CI checks (`ubuntu` 3.10/3.12, `windows` 3.12, `macos` 3.12), merge to `main`, create `feat/v0.1.0-c-native-runtime` | Done | Merged PR #1 at `3a64b13` (reran 1 transient macOS runner-queue timeout on run `50154279701`; 8/8 passed) |
| 1 | `ADR-0005` (pinned `SDL3` `3.4.16#1`, `Catch2` `3.16.0`, `vcpkg` baseline `6ade29bb`), `docs/decisions/README.md`, `THIRD_PARTY_NOTICES.md` | Done | `25988c6`; `check_docs_links` 116/116 |
| 2 | `vcpkg.json`, `vcpkg-configuration.json`, `cmake/`, `CMakePresets.json`, `.gitignore`/`.gitattributes`/`.editorconfig` + 5 new Agent Skills, `GEMINI.md`, `docs/ROADMAP.md` | Done | `79fdba4`, `c42b1a8`; `check_skills` 9/9, `check_docs_links` 145/145 |
| 3 | `src/core` & `src/presentation` (types, `FrameClock`, `FrameMetrics`, viewport/integer scaling/8:7 PAR, coordinate math, `256x224` `Framebuffer`, 5x7 font, `Calibration`/`Grid` scenes, HUD) | Done | `f8cae5e`; zero OS/SDL headers |
| 4 | `src/platform` & `src/app` + `CMakeLists.txt` (RAII `SDL3` host, `Windowed`/`Borderless`/`ExclusiveFullscreen`, nearest-neighbor `SDL_Renderer`, BMP capture, fixed-timestep loop, CLI) | Done | `39d88a2`; in-source build rejected (`exit 1`) |
| 5 | `tests/cpp` (`Catch2 v3` + `CTest`), `tools/build_win64.ps1`, Debug & Release builds (`/WX`), live Windows `direct3d11` validation (720p & native 4K), staged `dist/win64-release/` | Done | `3474357`, `7ffb4df`; Debug `17/17` (`0.56s`), Release `17/17` (`0.52s`), 0 warnings, 5 live captures + pixel-exact assertions passed, `SHA256SUMS.txt` verified |
| 6 | Multi-agent interoperability (`ADR-0006`, `CLAUDE.md`, `GEMINI.md`, `AGENTS.md`, `docs/HANDOFF.md`, `tools/sync_agent_skills.py`, `.claude/skills/`, `.claude/settings.json`, `.codex/config.toml`, extended `check_skills.py` & tests) | Done | `ebf36ae`; `sync_agent_skills --check` 9/9, `codex debug prompt-input` `exit 0` (9/9 skills + `AGENTS.md`) |
| 7 | CI native matrix (`.github/workflows/ci.yml`), `README.md`, `CHANGELOG.md`, `docs/testing/{README,evidence-v0.1.0-C}.md`, final checkpoint & `docs/HANDOFF.md` | Done | `8a63f47` + `HEAD`; `unittest` 25/25 (`21.507s`), see [evidence-v0.1.0-C.md](testing/evidence-v0.1.0-C.md) |

## Previous Completed Milestones

- **`v0.1.0-A`** — Completed on `main` at `94519a8` ([evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md)).
- **`v0.1.0-B`** — Completed on `main` at `3a64b13` (PR #1, [evidence-v0.1.0-B.md](testing/evidence-v0.1.0-B.md)).

## Environment & Local State

- **OS / Shell:** Windows, PowerShell 5.1; display observed at native `3840x2160` 120 Hz (200% DPI scaling)
- **Python / Git:** Python `3.15.2` (stdlib only), Git `2.52.0.windows.1` (`core.hooksPath = .githooks`)
- **Native toolchain:** Visual Studio 18 Community (`MSVC 14.52.37025`, `cl 19.52.37029` x64), bundled `vcpkg` (`2026-09-26-51bf87ca6e9bf3e622d84ff323bd202ab1ca0c0b`), CMake `4.3.4`, Ninja `1.13.2`
- **Agent CLIs installed:** `agy` `1.6.0`, `@google/gemini-cli` `0.23.0`, `claude` `2.1.352`, `codex-cli` `0.178.0` (global user configs untouched)
- **Staged Release bundle (git-ignored):** `dist/win64-release/earthbound-native.exe` (82,944 bytes, SHA-256 `73535f08e5d2b7e8b5b973ec1eba7123378db28882a83eb146056c0b837029dd`) + `SDL3.dll` + notices + `SHA256SUMS.txt`
- **Local visual captures (git-ignored):** `local/evidence/01..05.{bmp,png}` (procedural original demo only)
- **Local ROM & candidates:** `EarthBound (USA).sfc` (3,145,728 bytes, untouched, ignored) and `candidates/` (5 clones, 0 incorporated, ignored)

## Resume Immediately If Interrupted

1. Run `git status -sb`, `git log -n 8 --oneline`, and `python tools/install_hooks.py --check`.
2. Read [docs/HANDOFF.md](HANDOFF.md) and [docs/NEXT_TASKS.md](NEXT_TASKS.md). Confirm explicit user approval before pushing `feat/v0.1.0-c-native-runtime` or starting `v0.1.0-D`.
