# Next Tasks

## Completed Milestones

- **`v0.1.0-A`** — `main` `94519a8` ([evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md)).
- **`v0.1.0-B`** — `main` `3a64b13` (PR #1, [evidence-v0.1.0-B.md](testing/evidence-v0.1.0-B.md)).
- **`v0.1.0-C`** — `main` `ffd4bd3` (PR #2, 6/6 CI passed across Windows x64, Linux x64, and macOS arm64; [evidence-v0.1.0-C.md](testing/evidence-v0.1.0-C.md)).

## Active Milestone: `v0.1.0-D` — Classic Rendering Validation

Branch: `feat/v0.1.0-d-classic-rendering-validation` (strictly Classic scope per [ADR-0002](decisions/ADR-0002-initial-graphics-direction.md); no lighting, no generative filters, no post-processing).

- [x] **Block 0 — Close `v0.1.0-C` & branch `v0.1.0-D`**
  - Acceptance: PR #2 CI passes 6/6 across Windows/Linux/macOS; merged into `main` at `ffd4bd3`; `feat/v0.1.0-d-classic-rendering-validation` created.
- [x] **Block 1 — Implement `performance-engineering` & `fidelity-testing` skills**
  - Acceptance: Both canonical skills under `.agents/skills/`, synced via `tools/sync_agent_skills.py` to `.claude/skills/`, indexed in `GEMINI.md` and `docs/ROADMAP.md` (11/11 active); `check_skills.py` and `check_docs_links.py` exit `0`.
- [ ] **Block 2 — Runtime telemetry, `Motion` scene, 8K offscreen capture & refresh/VSync controls**
  - Acceptance: `FrameMetrics` / `FrameRecorder` / `compute_percentiles` (P50/P95/P99, jitter, over-budget), `aspect_ratio_error`, `SceneKind::Motion` (sweeping tear bar, 1px scroll stripes/checker, tick parity), enumerable `scene_palette()`, 6-line HUD, `render_offscreen_bmp` (up to `7680x4320`), `--refresh-hz`, `--vsync-interval`, `--offscreen-size`, `--deterministic-ticks`, `--warmup-frames`, `--benchmark-json`, `--info-json`, `F3` VSync toggle, desktop mode restored on exit.
- [ ] **Block 3 — Tests & reproducible fidelity/benchmark tools**
  - Acceptance: `Catch2` covers 8K (`19x`), `Par8x7` accuracy, percentiles, `Motion`, palette purity, and offscreen BMP; `tools/check_render_fidelity.py`, `tools/run_render_validation.py`, and `tests/test_render_fidelity.py` (stdlib only, synthetic fixtures) pass.
- [ ] **Block 4 — Live & offscreen validation, Release bundle & closeout**
  - Acceptance: Debug & Release (`/WX`, 0 warnings) pass `ctest`; `1080p`, `1440p`, `4K`, and `8K` (offscreen GPU) pass `check_render_fidelity.py` (`0` blur, `0` intra-block shimmer, `0` tear splits, matching reconstructed `256x224` SHA-256); live window benchmarks measure P50/P95/P99 across resolutions, refresh rates, and VSync intervals; new `0.1.0-d` Release bundle staged in git-ignored `dist/win64-release/`; `README.md`, `CHANGELOG.md`, `docs/testing/evidence-v0.1.0-D.md`, `STATUS.md`, `NEXT_TASKS.md`, and `HANDOFF.md` updated; all Python quality gates exit `0`.
