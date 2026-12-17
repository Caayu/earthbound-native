# Next Tasks

## Completed Milestones

- **`v0.1.0-A`** — `main` `94519a8` ([evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md)).
- **`v0.1.0-B`** — `main` `3a64b13` (PR #1, [evidence-v0.1.0-B.md](testing/evidence-v0.1.0-B.md)).
- **`v0.1.0-C`** — `main` `ffd4bd3` (PR #2, 6/6 CI across Windows x64, Linux x64, and macOS arm64; [evidence-v0.1.0-C.md](testing/evidence-v0.1.0-C.md)).
- **`v0.1.0-D`** — Completed locally on `feat/v0.1.0-d-classic-rendering-validation` (awaiting user approval to push and open PR; [evidence-v0.1.0-D.md](testing/evidence-v0.1.0-D.md)).

### `v0.1.0-D` Checklist (All Complete)

- [x] **Block 0 — Close `v0.1.0-C` & branch `v0.1.0-D`** (PR #2 merged at `ffd4bd3`; `feat/v0.1.0-d-classic-rendering-validation` created)
- [x] **Block 1 — Implement `performance-engineering` & `fidelity-testing` skills** (`a1ee558`; 11/11 active & synced)
- [x] **Block 2 — Runtime telemetry, `Motion` scene, 8K offscreen capture & refresh/VSync controls** (`aaeacc4`)
- [x] **Block 3 — Tests & reproducible fidelity/benchmark tools** (`330966e`)
- [x] **Block 4 — Live & offscreen validation, Release bundle & closeout** (`HEAD`)

## Pending Approval Before `v0.2.0`

- [ ] **Push `feat/v0.1.0-d-classic-rendering-validation`, open PR, confirm GitHub Actions CI (`Verify` + `Native C++20` Windows/Linux + `macos-15`), and merge into `main`**
  - Acceptance: Explicit user authorization; all 6 CI jobs pass cleanly.

## Next Milestone: `v0.2.0+` — **BLOCKED (Awaiting User Approval)**

Do **not** start `v0.2.0` (local ROM validation/asset loader, core execution layer,
audio, saves) until `v0.1.0-D` is reviewed/merged and the user explicitly
authorizes the next milestone.
