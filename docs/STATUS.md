# Project Status

**2026-12-17** — `v0.1.0` consolidates milestones A–D on `main` via
[PR #3](https://github.com/Caayu/earthbound-native/pull/3).
[Run the procedural demo](../README.md#run-the-demo) or review the
[six CI jobs](https://github.com/Caayu/earthbound-native/pull/3/checks).
[BUG-015](BUG_REGISTRY.md#bug-015) remains open for 4K fullscreen at 75 Hz.

> **Approved repository license:** `MIT` (exclusively for original code, tools, and docs; copyright holder `Caayu`)

## Block Checkpoint (`v0.1.0-D`)

| Block | Scope | Status | Commit / Verification |
| --- | --- | --- | --- |
| 0 | Open PR #2 (`v0.1.0-C`), fix `VCPKG_ROOT` shell resolution (`f0c4da5`) + consolidate `macos-15` arm64 job (`04ef079`), pass 6/6 CI, merge to `main`, create `feat/v0.1.0-d-classic-rendering-validation` | Done | Merged PR #2 at `ffd4bd3` (`50169375444`: 6/6 passed in `3m40s` across Windows, Linux, macOS) |
| 1 | Add `performance-engineering` & `fidelity-testing` skills (11/11 active), sync `.claude/skills/`, update `GEMINI.md`, `docs/ROADMAP.md` | Done | `a1ee558`; `check_skills` 11/11, `check_docs_links` 234/234 |
| 2 | C++20 runtime `0.1.0-d`: P50/P95/P99 ring buffer & `FrameRecorder`, `aspect_ratio_error`, `Motion` scene, 39-color `scene_palette()`, 6-line HUD (`@` glyph added), `--refresh-hz`, `--vsync-interval`, `--offscreen-size` (up to 8K), `--deterministic-ticks`, `--benchmark-json`, `--info-json`, `F3` VSync toggle | Done | `aaeacc4`; zero OS/SDL headers outside `src/platform/*.cpp` |
| 3 | `Catch2` tests (8K, `Par8x7`, percentiles, `Motion`, palette purity, offscreen BMP), `tools/check_render_fidelity.py`, `tools/run_render_validation.py`, `tests/test_render_fidelity.py` | Done | `330966e`; Debug `18/18` (`0.76s`), Release `18/18` (`0.57s`), 0 warnings (`/WX`) |
| 4 | Full GPU offscreen (`1080p`–`8K`) & live benchmark validation (`run_render_validation.py`, `50s`), staged Release bundle (`dist/win64-release/`), `README.md`, `CHANGELOG.md`, `evidence-v0.1.0-D.md`, `HANDOFF.md` closeout | Done | `9bff383`; see [evidence-v0.1.0-D.md](testing/evidence-v0.1.0-D.md) |
| 5 | Push branch and open PR #3, align CLI and window title with `0.1.0`, repeat local tests and record [BUG-015](BUG_REGISTRY.md#bug-015) | Done | `bd4f980`, 18/18 Debug and Release, 16/16 offscreen checks, 16 live benchmarks |

## Previous Completed Milestones

- **`v0.1.0-A`** — `main` `94519a8` ([evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md)).
- **`v0.1.0-B`** — `main` `3a64b13` (PR #1, [evidence-v0.1.0-B.md](testing/evidence-v0.1.0-B.md)).
- **`v0.1.0-C`** — `main` `ffd4bd3` (PR #2, 6/6 CI across Windows/Linux/macOS, [evidence-v0.1.0-C.md](testing/evidence-v0.1.0-C.md)).

## Environment & Local State

- **Staged Release bundle (git-ignored):** `dist/win64-release/earthbound-native.exe` (`0.1.0`) + `SDL3.dll` + notices + `SHA256SUMS.txt`
- **Local visual captures & benchmarks (git-ignored):** `local/evidence/v0.1.0/*.png` (11 PNGs, procedural only) and `local/benchmarks/v0.1.0/*.json` (`summary.json` + per-run JSONs)
- **Local ROM & candidates:** `EarthBound (USA).sfc` (3,145,728 bytes, untouched, ignored) and `candidates/` (5 clones, 0 incorporated, ignored)

## Resume Immediately If Interrupted

1. Run `git status -sb`, `git log -n 6 --oneline`, and `python tools/install_hooks.py --check`.
2. Read [HANDOFF.md](HANDOFF.md) and [NEXT_TASKS.md](NEXT_TASKS.md). No work on `v0.2.0` is authorized.
