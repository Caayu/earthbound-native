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

## `v0.1.0-B` — Licensing, Architecture & Candidate Evaluation *(Gated)*

- **Goal:** Decide the project's license, target architecture, build toolchain, and whether any external candidate is legally and technically viable.
- **Deliverables:**
  - Repository `LICENSE` (with user sign-off).
  - Deep licensing/provenance and technical evaluation of `candidates/` (still external/ignored).
  - `ADR-0003` selecting the core architecture and toolchain.
  - Local/CI verification conventions (including optional GitHub Actions once remote push is approved).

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
