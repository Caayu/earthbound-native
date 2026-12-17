# Project Status

> **Last updated:** 2026-12-17  
> **Active milestone:** `v0.1.0-D` — Classic Rendering Validation *(In progress)*  
> **Overall status:** `v0.1.0-C` merged into `main` at `ffd4bd3` (PR #2, 6/6 CI checks passed across Windows, Linux, and macOS); `v0.1.0-D` authorized and executing on `feat/v0.1.0-d-classic-rendering-validation`  
> **Branch:** `feat/v0.1.0-d-classic-rendering-validation` (branched from `main` at `ffd4bd3`; local only, **no push performed**)  
> **Approved repository license:** `MIT` (exclusively for original code, tools, and docs; copyright holder `Caayu`)

## Block Checkpoint (`v0.1.0-D`)

| Block | Scope | Status | Commit / Verification |
| --- | --- | --- | --- |
| 0 | Open PR #2 for `v0.1.0-C`, fix CI (`VCPKG_ROOT` shell resolution + consolidated `macos-15` arm64 job), pass 6/6 checks, merge to `main`, branch `feat/v0.1.0-d-classic-rendering-validation` | Done | Merged PR #2 at `ffd4bd3` (`50169375444`: `ubuntu` `1m3s`, `windows` `1m35s`, `macos-15` `3m20s`, 3 `Verify` jobs `13s–41s`) |
| 1 | Add `performance-engineering` and `fidelity-testing` skills (11/11 active), sync `.claude/skills/`, update `GEMINI.md`, `docs/ROADMAP.md` | Done | `HEAD` (in commit) |
| 2 | C++20 runtime: `0.1.0-d`, P50/P95/P99 ring buffer & `FrameRecorder`, `aspect_ratio_error`, `Motion` tear/shimmer/blur scene, enumerable `scene_palette()`, 6-line HUD, `--refresh-hz`, `--vsync-interval`, `--offscreen-size` (up to 8K), `--deterministic-ticks`, `--benchmark-json`, `--info-json`, `F3` VSync toggle | Pending | — |
| 3 | `Catch2` tests (8K, `Par8x7`, percentiles, `Motion`, palette purity, offscreen BMP), `tools/check_render_fidelity.py`, `tools/run_render_validation.py`, `tests/test_render_fidelity.py` | Pending | — |
| 4 | Debug/Release builds (`/WX`), full live + offscreen GPU validation (1080p–8K, refresh rates, P50/P95/P99, PNG previews), staged Release bundle, `README.md`, `CHANGELOG.md`, `evidence-v0.1.0-D.md`, `HANDOFF.md` closeout | Pending | — |

## Previous Completed Milestones

- **`v0.1.0-A`** — Completed on `main` at `94519a8` ([evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md)).
- **`v0.1.0-B`** — Completed on `main` at `3a64b13` (PR #1, [evidence-v0.1.0-B.md](testing/evidence-v0.1.0-B.md)).
- **`v0.1.0-C`** — Completed on `main` at `ffd4bd3` (PR #2, 6/6 CI across Windows/Linux/macOS, [evidence-v0.1.0-C.md](testing/evidence-v0.1.0-C.md)).

## Resume Immediately If Interrupted

1. Run `git status -sb`, `git log -n 5 --oneline`, and `python tools/install_hooks.py --check`.
2. Read [docs/HANDOFF.md](HANDOFF.md) and [docs/NEXT_TASKS.md](NEXT_TASKS.md) and continue the next pending block on `feat/v0.1.0-d-classic-rendering-validation`.
