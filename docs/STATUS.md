# Project Status

> **Last updated:** 2026-12-17  
> **Active milestone:** `v0.1.0-D` — Classic Rendering Validation *(Completed locally — awaiting push/PR approval)*  
> **Overall status:** Ready for review — all `v0.1.0-D` blocks completed on `feat/v0.1.0-d-classic-rendering-validation`; **11/11** Agent Skills active and synced; **do not advance to `v0.2.0`** without explicit user approval  
> **Branch:** `feat/v0.1.0-d-classic-rendering-validation` (branched from `main` at `ffd4bd3`; local only, **no push performed**)  
> **Approved repository license:** `MIT` (exclusively for original code, tools, and docs; copyright holder `Caayu`)

## Block Checkpoint (`v0.1.0-D`)

| Block | Scope | Status | Commit / Verification |
| --- | --- | --- | --- |
| 0 | Open PR #2 (`v0.1.0-C`), fix `VCPKG_ROOT` shell resolution (`f0c4da5`) + consolidate `macos-15` arm64 job (`04ef079`), pass 6/6 CI, merge to `main`, create `feat/v0.1.0-d-classic-rendering-validation` | Done | Merged PR #2 at `ffd4bd3` (`50169375444`: 6/6 passed in `3m40s` across Windows, Linux, macOS) |
| 1 | Add `performance-engineering` & `fidelity-testing` skills (11/11 active), sync `.claude/skills/`, update `GEMINI.md`, `docs/ROADMAP.md` | Done | `a1ee558`; `check_skills` 11/11, `check_docs_links` 234/234 |
| 2 | C++20 runtime `0.1.0-d`: P50/P95/P99 ring buffer & `FrameRecorder`, `aspect_ratio_error`, `Motion` scene, 39-color `scene_palette()`, 6-line HUD (`@` glyph added), `--refresh-hz`, `--vsync-interval`, `--offscreen-size` (up to 8K), `--deterministic-ticks`, `--benchmark-json`, `--info-json`, `F3` VSync toggle | Done | `aaeacc4`; zero OS/SDL headers outside `src/platform/*.cpp` |
| 3 | `Catch2` tests (8K, `Par8x7`, percentiles, `Motion`, palette purity, offscreen BMP), `tools/check_render_fidelity.py`, `tools/run_render_validation.py`, `tests/test_render_fidelity.py` | Done | `330966e`; Debug `18/18` (`0.76s`), Release `18/18` (`0.57s`), 0 warnings (`/WX`) |
| 4 | Full GPU offscreen (`1080p`–`8K`) & live benchmark validation (`run_render_validation.py`, `50s`), staged Release bundle (`dist/win64-release/`), `README.md`, `CHANGELOG.md`, `evidence-v0.1.0-D.md`, `HANDOFF.md` closeout | Done | `HEAD`; see [evidence-v0.1.0-D.md](testing/evidence-v0.1.0-D.md) |

## Previous Completed Milestones

- **`v0.1.0-A`** — `main` `94519a8` ([evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md)).
- **`v0.1.0-B`** — `main` `3a64b13` (PR #1, [evidence-v0.1.0-B.md](testing/evidence-v0.1.0-B.md)).
- **`v0.1.0-C`** — `main` `ffd4bd3` (PR #2, 6/6 CI across Windows/Linux/macOS, [evidence-v0.1.0-C.md](testing/evidence-v0.1.0-C.md)).

## Environment & Local State

- **Staged Release bundle (git-ignored):** `dist/win64-release/earthbound-native.exe` (`0.1.0-d`, `119,808` bytes, SHA-256 `992d15976e1abee704c9d4755f08c59e15afb87e06e3573df2f035135a8be317`) + `SDL3.dll` + notices + `SHA256SUMS.txt`
- **Local visual captures & benchmarks (git-ignored):** `local/evidence/v0.1.0-d/*.png` (11 PNGs, procedural only) and `local/benchmarks/v0.1.0-d/*.json` (`summary.json` + per-run JSONs)
- **Local ROM & candidates:** `EarthBound (USA).sfc` (3,145,728 bytes, untouched, ignored) and `candidates/` (5 clones, 0 incorporated, ignored)

## Resume Immediately If Interrupted

1. Run `git status -sb`, `git log -n 6 --oneline`, and `python tools/install_hooks.py --check`.
2. Read [docs/HANDOFF.md](HANDOFF.md) and [docs/NEXT_TASKS.md](NEXT_TASKS.md). Wait for explicit user authorization before pushing `feat/v0.1.0-d-classic-rendering-validation` or starting `v0.2.0`.
