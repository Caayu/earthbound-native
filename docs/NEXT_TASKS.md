# Next Tasks

## Completed Milestones

- **`v0.1.0-A`** — Completed on `main` at `94519a8`
  ([evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md)).
- **`v0.1.0-B`** — Merged into `main` via PR #1 at `3a64b13` after all 8 remote
  GitHub Actions checks passed
  ([evidence-v0.1.0-B.md](testing/evidence-v0.1.0-B.md)).
- **`v0.1.0-C`** — Completed locally on `feat/v0.1.0-c-native-runtime`
  (awaiting user approval to push and open PR; see
  [evidence-v0.1.0-C.md](testing/evidence-v0.1.0-C.md)).

### `v0.1.0-C` Checklist (All Complete)

- [x] **Block 0 — Close `v0.1.0-B` & branch `v0.1.0-C`** (PR #1 merged at `3a64b13`; `feat/v0.1.0-c-native-runtime` created)
- [x] **Block 1 — `ADR-0005` & `THIRD_PARTY_NOTICES.md`** (`25988c6`)
- [x] **Block 2 — `vcpkg`/CMake/Ninja skeleton & 5 `v0.1.0-C` Agent Skills** (`79fdba4`, `c42b1a8`)
- [x] **Block 3 — `src/core` & `src/presentation`** (`f8cae5e`)
- [x] **Block 4 — `src/platform`, `src/app` & `CMakeLists.txt`** (`39d88a2`)
- [x] **Block 5 — `Catch2 v3` tests, `tools/build_win64.ps1`, Debug/Release builds, live window validation & `dist/win64-release/`** (`3474357`, `7ffb4df`)
- [x] **Block 6 — Multi-agent interoperability (Gemini, Claude Code & Codex)** (`ebf36ae`)
- [x] **Block 7 — CI native matrix, `README.md`, `CHANGELOG.md`, evidence & closeout** (`8a63f47` + `HEAD`)

## Pending Approval Before `v0.1.0-D`

- [ ] **Push `feat/v0.1.0-c-native-runtime`, open PR, confirm GitHub Actions CI (`verify` + `native` on Windows/Linux/macOS), and merge into `main`**
  - Acceptance: Explicit user authorization; all CI matrix jobs pass (fix any Linux/macOS native warning or missing system header if observed); update `README.md` platform table once Linux x64 and macOS arm64 native builds succeed remotely.

## Next Milestone: `v0.1.0-D` — **BLOCKED (Awaiting User Approval)**

Do **not** start `v0.1.0-D` until `v0.1.0-C` is reviewed/merged and the user
explicitly approves the next milestone scope.
