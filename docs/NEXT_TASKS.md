# Next Tasks

## Completed Milestones

- **`v0.1.0-A`** — Completed on `main` at `94519a8`
  ([evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md)).
- **`v0.1.0-B`** — Completed on `feat/v0.1.0-b-project-foundation` (awaiting
  user approval to push and merge into `main`; see
  [evidence-v0.1.0-B.md](testing/evidence-v0.1.0-B.md)).

### `v0.1.0-B` Checklist (All Complete)

- [x] **Block 1 — Branch & Agent Skills infrastructure** (`e6f350d`)
- [x] **Block 2 — Candidate licensing & provenance audit** (`2942213`)
- [x] **Block 3 — Repository license & ADRs (`ADR-0003`, `ADR-0004`)** (`d535ed6`)
- [x] **Block 4 — Verification tooling & GitHub Actions CI** (`d770245`)
- [x] **Block 5 — `README.md` & public repository files** (`ff99ace`)
- [x] **Block 6 — Full local verification & Agent Skills discovery check** (verified against `ff99ace`: `unittest` 24/24, `check_staged --tracked` 43/43, `check_docs_links` 109/109, `check_skills` 4/4, live `agy` `1.6.0` discovery)
- [x] **Block 7 — Evidence log & milestone closeout** (`HEAD`: `evidence-v0.1.0-B.md`, `STATUS.md`, `NEXT_TASKS.md`, `ROADMAP.md`, `BUG_REGISTRY.md`, `README.md` roadmap status)

## Pending Approval Before `v0.1.0-C`

- [ ] **Push `feat/v0.1.0-b-project-foundation`, confirm remote GitHub Actions CI (`ubuntu-latest` 3.10/3.12, `windows-latest` 3.12, `macos-latest` 3.12), and merge into `main`**
  - Acceptance: User explicitly authorizes push/PR/merge; all 4 matrix jobs in `.github/workflows/ci.yml` pass; `README.md` CI badge and GitHub `MIT` license metadata render on `main`; `README.md` platform table updated to mark Linux x64 and macOS arm64 Python tooling confirmed once observed.

## Next Milestone: `v0.1.0-C` — **BLOCKED (Awaiting User Approval)**

Minimal Native Host & Presentation Prototype (strictly implementing
[ADR-0002](decisions/ADR-0002-initial-graphics-direction.md) and
[ADR-0003](decisions/ADR-0003-technical-foundation-and-cpp-architecture.md)).
Do **not** execute any item below until `v0.1.0-B` is merged/accepted and the
user explicitly authorizes `v0.1.0-C`.

1. **`ADR-0005` — Lock pinned `SDL3` & `Catch2 v3` versions and `vcpkg` baseline**
   - Acceptance: Exact pinned release tags/commit SHAs, SPDX licenses (`zlib`, `BSL-1.0`), and notices recorded in `THIRD_PARTY_NOTICES.md` and `ADR-0005` before adding `vcpkg.json` or build targets.
2. **CMake 3.22+ / Ninja build skeleton & `src/core` + `src/presentation` math**
   - Acceptance: `CMakeLists.txt` + `CMakePresets.json` (rejecting in-source builds, enforcing C++20 and strict warning flags), pure headless `src/presentation` integer-scaling / PAR-DAR / 4K (`3840x2160`) viewport and integer-nanosecond frame-pacing calculations, and `Catch2` + `CTest` unit tests passing with zero OS/GPU headers.
3. **Minimal `src/platform` native window & procedural synthetic test pattern**
   - Acceptance: Window presents an in-memory procedurally generated original test pattern (checkerboard/grid/border-alignment — zero proprietary assets or committed binaries) using nearest-neighbor sampling, exact integer scaling, and optional aspect-ratio toggle.
4. **Update CI & add `v0.1.0-C` Agent Skills**
   - Acceptance: CI builds and runs `CTest` (plus ASan/UBSan on Linux/macOS Debug) alongside existing Python guards; add the five `v0.1.0-C` skills (`cpp-engineering`, `native-build`, `pixel-rendering`, `platform-portability`, `release-engineering`) only once backed by real build/code files, passing `tools/check_skills.py`.
