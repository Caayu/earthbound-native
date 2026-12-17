# EarthBound Native

[![CI](https://github.com/Caayu/earthbound-native/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Caayu/earthbound-native/actions/workflows/ci.yml)

An independent, clean-room native reimplementation and digital-preservation
project targeting *EarthBound* (USA) / *Mother 2* (Japan) on modern desktop
platforms, built without distributing any copyrighted game code or assets.

> **Badge note:** The CI workflow (`.github/workflows/ci.yml`) was introduced in
> `v0.1.0-B` and reports live status on `main` once merged and executed on GitHub
> Actions.

## Current Status

- **Milestone:** `v0.1.0-B` — Professional Repository, Technical Foundation &
  Agent Skills.
- **No playable application or renderer exists yet.** There are currently no
  C++ source files, build targets, audio pipelines, or ROM asset extractors in
  this repository.
- **Implemented today:**
  - Cross-platform `.gitignore` (case-insensitive character-class patterns and
    unanchored directory rules) and LF-enforcing `.gitattributes`.
  - Versioned, fail-closed Git pre-commit guard (`.githooks/pre-commit`,
    `tools/check_staged.py`, `tools/install_hooks.py`) supporting `--staged`,
    `--tracked`, and `--files` modes.
  - Read-only SNES ROM integrity verifier (`tools/verify_rom.py`) with optional,
    safety-gated normalized copy emission (never committed).
  - Internal Markdown link/anchor validator (`tools/check_docs_links.py`) and
    Agent Skills validator (`tools/check_skills.py`).
  - Python `unittest` suites under `tests/` running strictly on synthetic
    fixtures.
  - Architecture Decision Records ([ADR-0001](docs/decisions/ADR-0001-repository-security-and-pre-commit.md)
    through [ADR-0004](docs/decisions/ADR-0004-repository-license.md)) and
    read-only dependency/license audits under `docs/audit/`.
  - GitHub Actions CI workflow (`.github/workflows/ci.yml`) and public
    repository governance templates.

See [docs/STATUS.md](docs/STATUS.md) for the live checkpoint and
[docs/NEXT_TASKS.md](docs/NEXT_TASKS.md) for active acceptance criteria.

## Technical Principles

- **Clean-room authorship:** Original code only. External reference clones under
  `candidates/` are git-ignored and excluded unless explicitly audited,
  licensed compatibly, and approved via ADR.
- **Strict IP and binary isolation:** ROMs, patches, saves, save states, game
  screenshots, and extracted SNES blobs are blocked by `.gitignore`, local Git
  hooks, and CI checks ([ADR-0001](docs/decisions/ADR-0001-repository-security-and-pre-commit.md)).
- **Faithful pixel-art presentation:** Crisp integer scaling, nearest-neighbor
  sampling, optional aspect-ratio correction, and consistent frame pacing — no
  generative/AI filters and no mandatory post-processing effects
  ([ADR-0002](docs/decisions/ADR-0002-initial-graphics-direction.md)).
- **Minimal dependencies:** Current repository tooling uses the Python 3.10+
  standard library exclusively. Future native dependencies are gated by SPDX
  compatibility, [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), and an ADR
  ([ADR-0003](docs/decisions/ADR-0003-technical-foundation-and-cpp-architecture.md)).
- **Evidence-based verification:** Automated tests run exclusively on synthetic,
  original, or verifiably licensed fixtures. Every milestone records executed
  commands, exit codes, and results under `docs/testing/`.

## Planned Features

The items below are **planned and not yet implemented** (governed by
[ADR-0002](docs/decisions/ADR-0002-initial-graphics-direction.md),
[ADR-0003](docs/decisions/ADR-0003-technical-foundation-and-cpp-architecture.md),
and [docs/ROADMAP.md](docs/ROADMAP.md)):

- Minimal native C++20 host window and build skeleton (CMake 3.22+ and Ninja).
- Classic pixel-art presentation pipeline supporting:
  - Exact integer scaling (e.g., 256x224 up to 9x = 2304x2016 on 3840x2160 4K).
  - Nearest-neighbor sampling with no forced bilinear blur.
  - Optional user-selected aspect-ratio correction (e.g., 8:7 PAR / 4:3 DAR vs.
    1:1 square pixels).
  - Deterministic frame pacing using integer-nanosecond timing.
  - Verification via procedurally generated synthetic test patterns.
- User-supplied local ROM validation and runtime/local asset loading (`v0.2.0+`).
- Core execution layer, audio pipeline, input handling, and save persistence
  (`v0.2.0+`).

**Explicit non-goals for the initial presentation pipeline:** AI/ML upscaling,
frame generation, generative texture synthesis, and mandatory CRT, scanline,
bloom, or blur effects.

## High-Level Architecture

### Current Repository Layout (`v0.1.0-B`)

```text
.agents/skills/   # On-demand workspace Agent Skills (4 active in v0.1.0-B)
.githooks/        # Versioned fail-closed pre-commit hook (LF, mode 100755)
.github/          # CI workflow, issue forms, and pull request template
docs/
  audit/          # Repository and candidate licensing/provenance audits
  decisions/      # Architecture Decision Records (ADR-0001 .. ADR-0004)
  testing/        # Verification contracts and milestone evidence logs
tests/            # Python unittest suites (synthetic fixtures only)
tools/            # Stdlib-only verification, hook, link, and skill scripts
```

### Planned Native Module Layout (`v0.1.0-C+`)

Per [ADR-0003](docs/decisions/ADR-0003-technical-foundation-and-cpp-architecture.md),
dependencies remain strictly acyclic so core and viewport logic stay testable
without a GPU context or OS headers:

```text
src/app          (entry point, CLI, wiring)
  ├── src/platform     (thin OS host: window, events, graphics backend, input, audio)
  │     └── src/presentation  (pure integer-scale, PAR/DAR, frame-pacing math)
  │           └── src/core    (C++20 stdlib only: types, endianness, timing, hashing)
  └── src/assets       (user-supplied local ROM validation & loader; v0.2.0+)
        └── src/core
```

- **Language & build baseline:** ISO C++20, CMake 3.22+, Ninja, `CMakePresets.json`.
- **Dependency resolution:** CMake `find_package(CONFIG)` with opt-in `vcpkg`
  manifest mode pinned to an explicit registry baseline (no Git submodules).
- **Shortlisted graphics/host backend:** `SDL3` (`zlib` license), to be
  finalized in a dedicated `v0.1.0-C` ADR prior to implementation.

## Development Requirements

### Current (`v0.1.0-B` Tooling & Tests)

- **Git** (with POSIX `/bin/sh` available for `.githooks/pre-commit`; included
  with Git for Windows).
- **Python 3.10+** (standard library only; no third-party packages required).

### Planned (`v0.1.0-C+` Native C++20 Build — Not Required Yet)

- **C++20 compiler:** MSVC v143+ (Visual Studio 2022+) on Windows, GCC 12+ or
  Clang 16+ on Linux, or Apple Clang 15+ (Xcode 15+) on macOS.
- **CMake 3.22+** and **Ninja**.
- **Optional:** `vcpkg` (manifest mode) when system packages are unavailable.

## Setup

Git does not automatically enable repository-managed hook paths on clone. Run
the hook installer once after cloning:

**Windows (PowerShell):**

```powershell
git clone https://github.com/Caayu/earthbound-native.git
cd earthbound-native
python tools/install_hooks.py
python tools/install_hooks.py --check
```

**Linux / macOS:**

```sh
git clone https://github.com/Caayu/earthbound-native.git
cd earthbound-native
python3 tools/install_hooks.py
python3 tools/install_hooks.py --check
```

*(Optional)* To verify your own legally obtained local *EarthBound (USA)* ROM
read-only (kept untracked and git-ignored):

```sh
python tools/verify_rom.py "path/to/EarthBound (USA).sfc"
```

## Running Tests & Checks

All automated tests use dynamically generated synthetic fixtures inside
temporary directories and never touch any ROM file. Run the exact checks used
by `.github/workflows/ci.yml`:

```sh
# 1. Confirm local hook configuration
python tools/install_hooks.py --check

# 2. Verify all tracked Git index blobs (hooks, 100755 mode, LF, .gitignore, binaries, ROM hashes)
python tools/check_staged.py --tracked --repo-root .

# 3. Verify staged entries (if any)
python tools/check_staged.py --staged --repo-root .

# 4. Validate internal Markdown links and heading anchors
python tools/check_docs_links.py --repo-root .

# 5. Validate workspace Agent Skills metadata and GEMINI.md index
python tools/check_skills.py --repo-root .

# 6. Run automated unit tests
python -m unittest discover -s tests -v
```

Use `python3` in place of `python` on Linux/macOS where applicable. See
[docs/testing/README.md](docs/testing/README.md) for exit-code contracts and
JSON output options.

## Target Platforms

| Platform | Tier | Python Tooling & Guards (`v0.1.0-B`) | Native C++20 Build (`v0.1.0-C+`) |
| --- | --- | --- | --- |
| Windows x64 | Tier 1 (Primary) | **Confirmed** (verified locally on Windows, Python 3.15.2; CI configured) | Planned |
| Linux x64 | Tier 1 (Primary) | Configured in CI (`ubuntu-latest`, Python 3.10 & 3.12); **awaiting remote CI run** | Planned |
| macOS arm64 | Tier 2 (Secondary) | Configured in CI (`macos-latest`, Python 3.12); **awaiting remote CI run** | Planned |
| Linux arm64 | Tier 2 (Secondary) | Planned | Planned |

## Roadmap Summary

Milestones execute sequentially and advance only after exit criteria are
verified and explicitly approved. See [docs/ROADMAP.md](docs/ROADMAP.md) for
full details (including the Agent Skills implementation schedule).

| Milestone | Focus | Status |
| --- | --- | --- |
| `v0.1.0-A` | Security guard, hardened `.gitignore`/`.gitattributes`, `verify_rom.py`, ADRs `0001`–`0002`, baseline governance | Completed (2026-12-17) |
| `v0.1.0-B` | Public repo docs, `MIT` license, candidate audit, `ADR-0003`–`0004`, CI workflow, link/skill validators, Agent Skills | Completed (2026-12-17) |
| `v0.1.0-C` | Minimal C++20 native host, CMake/Ninja build skeleton, `ADR-0002` pixel-art prototype (synthetic patterns only) | Planned |
| `v0.2.0+` | Local ROM validation/asset loader, core execution layer, audio, input, saves, differential fidelity tests | Future |

## Proprietary Assets Policy

- **Zero proprietary content is included or distributed.** Do not commit, upload
  in issues/pull requests, or link to ROM images, IPS/BPS/UPS patches, save RAM,
  save states, memory dumps, SPC/BRR/CHR/PAL dumps, sprites, or screenshots of
  the original game.
- Attempting to force-stage ignored files (`git add -f`) or renamed/headered
  ROMs is blocked by `.githooks/pre-commit` and `tools/check_staged.py --tracked`.
  Never bypass hooks with `--no-verify`.
- Any future tracked binary test fixture (such as an original pixel-art pattern)
  must be original or verifiably licensed and explicitly allowlisted via an ADR
  ([ADR-0001](docs/decisions/ADR-0001-repository-security-and-pre-commit.md)).

## Licensing & Attributions

- Original code, scripts, and documentation in this repository are licensed
  under the **MIT License** — see [LICENSE](LICENSE) and
  [ADR-0004](docs/decisions/ADR-0004-repository-license.md).
- `LICENSE` does **not** relicense third-party code, external disassemblies, or
  proprietary game assets.
- **Third-party code currently incorporated:** None.
- Five external reference repositories kept locally under git-ignored
  `candidates/` were audited in `v0.1.0-B` and **none** were incorporated due
  to missing licenses (`BrianPugh/earthbound`, `nickclyde/EarthBoundRecomp`,
  `Herringway/ebsrc`), unlicensed upstream derivation and mixed/bundled
  dependencies (`TheRunaway5/Phase-Distorter`), or non-OSI noncommercial terms
  and uninitialized submodules (`RetroPortingToolKit/snesrecomp`). See
  [docs/audit/2026-12-17-candidate-audit.md](docs/audit/2026-12-17-candidate-audit.md)
  and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the complete record.

## Disclaimer

*EarthBound Native* is an independent research, software-engineering, and
digital-preservation project. It is **not** affiliated
with, endorsed by, sponsored by, or associated with Nintendo Co., Ltd., APE Inc.,
Creatures Inc., Shigesato Itoi, or HAL Laboratory, Inc. *EarthBound*,
*Mother 2*, and *Super Nintendo Entertainment System* are trademarks of their
respective owners.
