# Cross-Agent Handoff

> **Last updated:** 2026-12-17  
> **Protocol:** Universal resume record for Gemini / Antigravity CLI, Claude Code, and OpenAI Codex ([ADR-0006](decisions/ADR-0006-multi-agent-interoperability.md)). Never rely on private agent transcripts or machine-local paths.

## Current Branch & Commit

- **Branch:** `feat/v0.1.0-d-classic-rendering-validation` (branched from `main` at `ffd4bd3`; local only, **not pushed**)
- **Latest milestone closeout commit:** `HEAD` (see `git log -n 1 --oneline` and [STATUS.md](STATUS.md))
- **Base `main`:** `ffd4bd3` (PR #2 merged `v0.1.0-C` after 6/6 CI checks passed across Windows, Linux, and macOS)

## Stage Objective

Complete **`v0.1.0-D` — Classic Rendering Validation** (validate integer scaling at 1080p/1440p/4K/8K, optional `8:7` PAR correction, multiple resolutions & refresh rates, frametime `P50/P95/P99`, zero blur/shimmering/tearing/regression using procedural fixtures only, implement the final 2 skills `performance-engineering` and `fidelity-testing`, and deliver an updated Release Windows x64 playtest executable). Strictly Classic scope per [ADR-0002](decisions/ADR-0002-initial-graphics-direction.md); do **not** advance to `v0.2.0`.

## Completed Work

- Closed `v0.1.0-C`: fixed `VCPKG_ROOT` shell resolution (`f0c4da5`) and consolidated macOS CI into one `macos-15` arm64 job (`04ef079`), passed 6/6 CI checks (`50169375444`, `3m40s`), merged PR #2 to `main` (`ffd4bd3`).
- Added and synced the final two canonical skills (`performance-engineering`, `fidelity-testing`; **11/11** planned skills active in `.agents/skills/` and synced to `.claude/skills/`, `a1ee558`).
- Upgraded runtime to `0.1.0-d` (`aaeacc4`): nearest-rank `compute_percentiles`, allocation-free 512-frame rolling ring buffer in `FrameMetrics`, `FrameRecorder` with warmup, `aspect_ratio_error()`, `SceneKind::Motion` (sweeping 4px tear bar, 1px scroll stripes/checker, tick parity), 39-color enumerable `scene_palette()`, 6-line HUD (with added `@` glyph), `--refresh-hz`, `--vsync-interval` (`F3` toggle), `render_offscreen_bmp()` (up to `max_texture_size`), `--offscreen-size`, `--deterministic-ticks`, `--warmup-frames`, `--benchmark-json`, `--info-json`, and desktop-mode restoration on exit.
- Added 8K/PAR/percentile/`Motion`/palette-purity/offscreen `Catch2` tests plus `tools/check_render_fidelity.py`, `tools/run_render_validation.py`, and `tests/test_render_fidelity.py` (`330966e`).
- Executed full GPU offscreen (`1080p`–`8K`) fidelity matrix & 16 live real-window benchmarks, staged Release Windows x64 playtest bundle in git-ignored `dist/win64-release/`, and updated `README.md`, `CHANGELOG.md`, `docs/ROADMAP.md`, `docs/testing/{README,evidence-v0.1.0-D}.md`.

## Work in Progress

- None. All `v0.1.0-D` blocks are complete and awaiting user review and explicit authorization to push/open PR for `feat/v0.1.0-d-classic-rendering-validation` or start `v0.2.0`.

## Modified Files

- **Working tree:** Expected clean after final closeout commit (`git status -sb`).
- **Tracked areas added/updated on branch:** `.agents/skills/{performance-engineering,fidelity-testing}/`, `.claude/skills/{performance-engineering,fidelity-testing}/`, `GEMINI.md`, `src/{core,presentation,platform,app}/`, `tests/cpp/`, `tests/test_render_fidelity.py`, `tools/{check_render_fidelity.py,run_render_validation.py}`, `README.md`, `CHANGELOG.md`, `docs/{STATUS,NEXT_TASKS,ROADMAP,HANDOFF}.md`, `docs/testing/{README,evidence-v0.1.0-D}.md`.
- **Git-ignored local outputs (never commit):** `build/`, `dist/win64-release/`, `local/evidence/v0.1.0-d/`, `local/benchmarks/v0.1.0-d/`.

## Architectural Decisions

- [ADR-0001](decisions/ADR-0001-repository-security-and-pre-commit.md) — Security guard, binary allowlist, zero symlinks/submodules.
- [ADR-0002](decisions/ADR-0002-initial-graphics-direction.md) — Classic pixel-art scope (no generative filters or mandatory effects).
- [ADR-0003](decisions/ADR-0003-technical-foundation-and-cpp-architecture.md) — ISO C++20, CMake/Ninja, acyclic modules, strict warnings.
- [ADR-0004](decisions/ADR-0004-repository-license.md) — `MIT` license for original works only.
- [ADR-0005](decisions/ADR-0005-native-dependencies-and-vcpkg-baseline.md) — Pinned `SDL3` `3.4.16#1`, `Catch2` `3.16.0`, `vcpkg` baseline `6ade29bb`.
- [ADR-0006](decisions/ADR-0006-multi-agent-interoperability.md) — Multi-agent entrypoints, symlink-free `.claude/skills/` sync, handoff contract, safe configs.

## Tests & Checks Executed

- Full commands and tables in [docs/testing/evidence-v0.1.0-D.md](testing/evidence-v0.1.0-D.md).
- Summary: Debug `18/18` (`0.76s`) and Release `18/18` (`0.57s`) with `/WX` and 0 warnings; `16/16` GPU offscreen fidelity checks (`1080p`–`8K`, `1:1` & `8:7`) passed with 0 blur/shimmer/tear and identical reconstructed `256x224` SHA-256 per scene/tick; `16/16` live real-window benchmarks passed (plus isolated `bdr-4k-mot` and `fs-4k-75hz` 60-warmup rechecks); `dist/win64-release/` `SHA256SUMS.txt` verified; all Python guards/validators/27 `unittest` tests and `codex debug prompt-input` (11/11 skills) passed; ROM untouched.

## Known Errors

- None open in [BUG_REGISTRY.md](BUG_REGISTRY.md). Two minor issues fixed inline during `v0.1.0-D`: missing `@` glyph in `src/presentation/bitmap_font.cpp` and slow per-pixel `REQUIRE` in `tests/cpp/test_demo_scene.cpp`.
- Observed host hardware caveat (documented, not a renderer bug): `3840x2160@75Hz` on this host monitor/DXGI driver paced `P50=10.02ms` / `P95=13.38ms` even with 60 warmup frames; `60`, `100`, and `120 Hz` locked cleanly.

## Blockers

- **Remote CI for `v0.1.0-D` not yet run:** `feat/v0.1.0-d-classic-rendering-validation` is local only awaiting explicit user authorization to push and open a PR.

## Recommended Next Action

1. Wait for explicit user approval to push `feat/v0.1.0-d-classic-rendering-validation` and open a PR against `main`.
2. After all 6 CI checks pass and PR merges, wait for explicit user approval before starting `v0.2.0`.

## Handoff Protocol

- Read this file together with [STATUS.md](STATUS.md) and [NEXT_TASKS.md](NEXT_TASKS.md) at the start of any cross-agent or resumed session.
- Keep entries concise and link to ADRs/evidence instead of duplicating logs.
- Keep all ten required `##` headings intact (`tools/check_skills.py` validates them).
- Never record secrets, API keys, absolute machine paths, or proprietary game data here.
