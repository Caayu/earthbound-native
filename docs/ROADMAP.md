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

## `v0.1.0-B` — Professional Repository, Technical Foundation & Agent Skills *(Completed — 2026-12-17, awaiting push/merge)*

- **Goal:** Establish public GitHub presentation, approved repository license, candidate licensing/provenance audit, CI verification, core technical architecture (`ADR-0003`), and on-demand Agent Skills infrastructure.
- **Deliverables:**
  - Minimalist, technical, English `README.md` and public repository files (`LICENSE`, `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md`, `.editorconfig`, issue and PR templates).
  - Repository `LICENSE` (MIT, approved by copyright holder for original works only) recorded in an ADR.
  - Deep licensing/provenance and technical audit of `candidates/` (still external/ignored, zero unapproved code incorporated) and updated `THIRD_PARTY_NOTICES.md`.
  - `ADR-0003` defining C++ standard, toolchain, build system, dependency management, testing strategy, future module layout, cross-platform strategy, and graphics backend selection criteria.
  - Verification tooling (`--tracked` guard mode, internal Markdown link checker, Agent Skills validator) and GitHub Actions CI across Windows, Linux, and macOS.
  - Workspace Agent Skills infrastructure under `.agents/skills/` implementing the 4 skills needed for `v0.1.0-B` and scheduling the remaining 7 below.
- **Non-goals:** No C++ build skeleton or renderer yet, no ROM extraction, no third-party code incorporation, no unapproved `git push` or merge.

## `v0.1.0-C` — Minimal Native Host & Presentation Prototype *(Planned)*

- **Goal:** Stand up the minimal native window/host shell and classic pixel-art presentation pipeline strictly implementing [ADR-0002](decisions/ADR-0002-initial-graphics-direction.md).
- **Deliverables:**
  - Build skeleton and window/swapchain scaffold.
  - Integer scaling, nearest-neighbor sampling, optional aspect-ratio correction, 4K output capability, and consistent frame pacing.
  - Verified strictly with original or properly licensed synthetic test patterns (no proprietary assets).

## `v0.2.0+` — Core Engine, Audio, Save & Asset Loader *(Future)*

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
| `cpp-engineering` | Planned | `v0.1.0-C` | C++20 coding conventions, strict warning flags, fixed-width types, module boundaries, and sanitizer hygiene once native C++ sources exist. |
| `native-build` | Planned | `v0.1.0-C` | CMake 3.22+/Ninja configuration, `CMakePresets.json`, pinned `find_package`/vcpkg dependency resolution, and CTest execution once the build skeleton lands. |
| `pixel-rendering` | Planned | `v0.1.0-C` | Classic pixel-art presentation per [ADR-0002](decisions/ADR-0002-initial-graphics-direction.md) (integer scaling, nearest-neighbor sampling, optional PAR/DAR correction, 4K output) tested strictly with synthetic/original patterns. |
| `platform-portability` | Planned | `v0.1.0-C` | Native OS/window/HiDPI/UTF-8 path/endianness portability across Windows, Linux, and macOS once `platform/` host code begins. (Repo-level LF and `.gitignore` rules are handled by `quality-gates`.) |
| `release-engineering` | Planned | `v0.1.0-C` | Tagging, release notes cut from `CHANGELOG.md`, artifact packaging, SHA-256 checksums, and third-party notice bundling for the first tagged pre-release. |
| `performance-engineering` | Planned | `v0.2.0+` | Frame-pacing telemetry, reproducible profiling, memory/allocation budgets, and regression benchmarks once a live native executable and workload exist. |
| `fidelity-testing` | Planned | `v0.2.0+` | User-supplied local ROM validation and differential/golden-trace verification against reference behavior once the asset loader and core execution layer exist. |
