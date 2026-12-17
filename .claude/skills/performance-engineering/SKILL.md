---
name: performance-engineering
description: >-
  Measure and report reproducible frametime percentiles (P50, P95, P99), jitter,
  VSync pacing across refresh rates, and hot-path allocation hygiene for the
  native C++20 runtime.
---

<!-- GENERATED ADAPTER: edit .agents/skills/performance-engineering/SKILL.md and run `python tools/sync_agent_skills.py` -->

# Performance Engineering

Follow repository evidence rules in [AGENTS.md](../../../AGENTS.md) and timing
contracts in [ADR-0003](../../../docs/decisions/ADR-0003-technical-foundation-and-cpp-architecture.md).

## Activation

- **Use when:** editing `src/core/clock.*`, benchmark/telemetry CLI flags, HUD
  metrics, swapchain/VSync pacing, or running/recording native benchmarks under
  `local/benchmarks/`.
- **Skip when:** editing governance docs, link validators, or license audits.

## Procedure

1. **Keep the hot path allocation-free:** Use fixed-capacity ring buffers (no
   per-frame `std::vector` growth or string formatting in non-HUD paths) and
   monotonic integer nanoseconds (`int64_t`) from `SDL_GetTicksNS()`.
2. **Exclude startup transients:** Always discard an explicit `--warmup-frames`
   window (e.g., `30` frames) before recording steady-state samples, and report
   both `warmup_frames` and `measured_frames`.
3. **Report full distributions, not averages alone:** Record `fps`, `avg_ms`,
   `min_ms`, `p50_ms`, `p95_ms`, `p99_ms`, `max_ms`, `jitter_p99_p50_ms`
   (nearest-rank `ceil(p * N) - 1`), `budget_ms`, `over_budget_count`,
   `display_refresh_hz`, `requested_vsync`, `actual_vsync`, `renderer_name`,
   and `drawable_size`.
4. **Test Release builds across real modes:** Benchmark the staged Release
   binary (`dist/win64-release/earthbound-native.exe`) across windowed,
   borderless, and exclusive fullscreen modes, multiple refresh rates, and
   VSync intervals (`1`, `2`, `0`).
5. **Keep raw outputs git-ignored:** Save JSON reports strictly under
   `local/benchmarks/` and summarize reproducible commands and tables into
   `docs/testing/evidence-<milestone>.md`.

## Constraints

- Never report Debug-build numbers as Release performance or invent estimates.
- Never extrapolate a single refresh rate or `SDL_VIDEODRIVER=dummy` result to
  real GPU display pacing; distinguish offscreen/dummy from live runs clearly.
- Do not introduce speculative thread pools, job systems, or custom allocators
  without measured evidence justifying them.

## Acceptance Criteria

- Every published P50/P95/P99 figure traces to a recorded JSON benchmark file
  produced by a repeatable command in the milestone evidence log.
- `FrameClock` / `FrameMetrics` / `compute_percentiles` unit tests pass.
- Zero benchmark artifacts appear in `git status -sb`.
