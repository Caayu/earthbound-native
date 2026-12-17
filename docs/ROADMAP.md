# Roadmap

Milestones execute **sequentially**. Advancing past a milestone requires its
exit criteria to be verified with recorded evidence and explicit user approval.

## `v0.1.0-A` — Repository Foundation & Agent Infrastructure *(Completed — 2026-12-17)*

- **Goal:** Establish a secure, versioned, reproducible, and session-recoverable repository foundation.
- **Deliverables:**
  - Hardened `.gitignore` (case-insensitive patterns, nested dirs) and `.gitattributes` (LF enforcement).
  - Versioned fail-closed pre-commit guard (`.githooks/pre-commit`, `tools/check_staged.py`, `tools/install_hooks.py`) tested with synthetic fixtures.
  - Corrected `tools/verify_rom.py` with consistent JSON schema, exit codes, and synthetic tests.
  - Agent rules (`AGENTS.md`, `GEMINI.md`), governance docs, ADRs, initial audit record, and `THIRD_PARTY_NOTICES.md`.
  - Initial graphics direction recorded in [ADR-0002](decisions/ADR-0002-initial-graphics-direction.md).
- **Non-goals:** No renderer, no emulator/recompiler integration, no ROM extraction, no third-party code incorporation, no `git push`.

## `v0.1.0-B` — Professional Repository, Technical Foundation & Agent Skills *(Completed — 2026-12-17, PR #1 `3a64b13`)*

- **Goal:** Establish public GitHub presentation, approved repository license, candidate licensing/provenance audit, CI verification, core technical architecture (`ADR-0003`), and on-demand Agent Skills infrastructure.
- **Deliverables:**
  - Minimalist, technical, English `README.md` and public repository files (`LICENSE`, `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md`, `.editorconfig`, issue and PR templates).
  - Repository `LICENSE` (MIT, approved by copyright holder for original works only) recorded in an ADR.
  - Deep licensing/provenance and technical audit of `candidates/` (still external/ignored, zero unapproved code incorporated) and updated `THIRD_PARTY_NOTICES.md`.
  - `ADR-0003` defining C++ standard, toolchain, build system, dependency management, testing strategy, future module layout, cross-platform strategy, and graphics backend selection criteria.
  - Verification tooling (`--tracked` guard mode, internal Markdown link checker, Agent Skills validator) and GitHub Actions CI across Windows, Linux, and macOS.
  - Workspace Agent Skills infrastructure under `.agents/skills/` implementing the 4 skills needed for `v0.1.0-B` and scheduling the remaining 7 below.
- **Non-goals:** No C++ build skeleton or renderer yet, no ROM extraction, no third-party code incorporation, no unapproved `git push` or merge.

## `v0.1.0-C` — Native Runtime Foundation *(Completed — 2026-12-17, PR #2 `ffd4bd3`)*

- **Goal:** Stand up the minimal native window/host shell and classic pixel-art presentation pipeline strictly implementing [ADR-0002](decisions/ADR-0002-initial-graphics-direction.md), plus multi-agent interoperability ([ADR-0006](decisions/ADR-0006-multi-agent-interoperability.md)).
- **Deliverables:**
  - ISO C++20 / CMake 3.22+ / Ninja / pinned `vcpkg` manifest (`SDL3` `3.4.16#1`, `Catch2` `3.16.0`, [ADR-0005](decisions/ADR-0005-native-dependencies-and-vcpkg-baseline.md)).
  - Acyclic `core`, `presentation`, `platform`, and `app` modules, `256x224` framebuffer, nearest-neighbor integer scaling (up to 4K `9x`), optional `8:7` PAR, fullscreen/borderless modes, diagnostic HUD, `Catch2` tests, and Windows/Linux/macOS CI.
  - Multi-agent interoperability for Gemini / Antigravity CLI, Claude Code, and OpenAI Codex (`.claude/skills/` deterministic adapter sync, `docs/HANDOFF.md`, safe configs).

## `v0.1.0-D` — Classic Rendering Validation *(Completed — 2026-12-17, [PR #3](https://github.com/Caayu/earthbound-native/pull/3))*

- [v0.1.0 validation](testing/evidence-v0.1.0-D.md) covers procedural scenes from 1080p through 8K offscreen, 8:7 PAR, VSync and frame time percentiles. [BUG-015](BUG_REGISTRY.md#bug-015) tracks 75 Hz pacing.
- **Non-goals:** No lighting, no generative filters, no CRT/scanline/bloom post-processing, no speculative engine abstractions, no ROM assets.

## `v0.2.0` — Native Execution Research

Compile a small 65C816 subset to C++20 at build time, validate synthetic
programs and display the result in SDL3. See [ADR-0007](decisions/ADR-0007-static-translation.md)
and [acceptance criteria](NEXT_TASKS.md).

## Later work — Core Engine, Audio, Save & Asset Loader *(Future)*

- User-supplied local ROM validation and runtime/local asset loading (never committed).
- Core game execution layer, audio pipeline, input handling, and save persistence.
- Regression tests and differential verification defined after `ADR-0003`.

## Agent Skills Roadmap

Skills follow the open `.agents/skills/<name>/SKILL.md` layout (see
[GEMINI.md](../GEMINI.md#agent-skills-strategy)). Only skills backed by real,
active repository tools and architecture are implemented immediately; remaining
skills are scheduled alongside the milestones that introduce their code and
workflows.

| Skill | Status | Target Milestone | Scope & Trigger |
| --- | --- | --- | --- |
| `project-continuity` | Implemented | `v0.1.0-B` | Session orientation, branching, `STATUS`/`NEXT_TASKS`/`BUG_REGISTRY` checkpointing, incremental commits, and milestone closeout. |
| `dependency-compliance` | Implemented | `v0.1.0-B` | Candidate and dependency licensing, provenance, transitive obligations, `THIRD_PARTY_NOTICES.md`, and licensing ADRs. |
| `quality-gates` | Implemented | `v0.1.0-B` | Hook verification, security/integrity guards, link/skill validators, automated tests, and milestone evidence logging. |
| `github-maintenance` | Implemented | `v0.1.0-B` | `README.md`, public governance files, changelog hygiene, issue/PR templates, truthful badges, and GitHub Actions workflows. |
| `cpp-engineering` | Implemented | `v0.1.0-C` | C++20 coding conventions, strict warning flags, fixed-width types, RAII ownership, module boundaries, and sanitizer hygiene. |
| `native-build` | Implemented | `v0.1.0-C` | CMake 3.22+/Ninja configuration, `CMakePresets.json`, pinned `find_package`/vcpkg manifest resolution, and CTest execution. |
| `pixel-rendering` | Implemented | `v0.1.0-C` | Classic pixel-art presentation per [ADR-0002](decisions/ADR-0002-initial-graphics-direction.md) (integer scaling, nearest-neighbor sampling, optional PAR/DAR correction, 4K output) tested strictly with synthetic/original patterns. |
| `platform-portability` | Implemented | `v0.1.0-C` | Native OS/window/HiDPI/fullscreen/UTF-8 path/monotonic timing portability across Windows, Linux, and macOS. (Repo-level LF and `.gitignore` rules are handled by `quality-gates`.) |
| `release-engineering` | Implemented | `v0.1.0-C` | Reproducible git-ignored staging, third-party notice bundling, SHA-256 checksums, release notes cut from `CHANGELOG.md`, and authorized tagging. |
| `performance-engineering` | Implemented | `v0.1.0-D` | Frame-pacing telemetry (P50/P95/P99, jitter), VSync pacing across refresh rates, reproducible benchmarks, and hot-path allocation hygiene. |
| `fidelity-testing` | Implemented | `v0.1.0-D` | Pixel-exact Classic rendering checks (1080p–8K, `8:7` PAR, zero blur/shimmer/tear, deterministic hashes) and future differential verification. |
