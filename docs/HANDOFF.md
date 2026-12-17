# Cross-Agent Handoff

> **Last updated:** 2026-12-17  
> **Protocol:** Universal resume record for Gemini / Antigravity CLI, Claude Code, and OpenAI Codex ([ADR-0006](decisions/ADR-0006-multi-agent-interoperability.md)). Never rely on private agent transcripts or machine-local paths.

## Current Branch & Commit

`main` · [PR #3](https://github.com/Caayu/earthbound-native/pull/3) from
`feat/v0.1.0-d-classic-rendering-validation`. The final runtime revision is
`bd4f980`. Use `gh pr view 3 --json state,mergeCommit` for the integration SHA.

## Stage Objective

Consolidate `v0.1.0` through Classic rendering validation with original
procedural scenes. [Build and run the demo](../README.md#run-the-demo).

## Completed Work

- Milestones A–C established repository protections, the C++20 runtime and CI.
- D validated scaling through 8K offscreen, motion patterns, frame times
  and VSync. The [checkpoint table](STATUS.md) lists the individual commits.
- The consolidated executable reports `0.1.0`. The changelog remains under
  `Unreleased`. No tag or GitHub Release was created.

## Work in Progress

None for the next milestone. See [NEXT_TASKS.md](NEXT_TASKS.md) for integration checks.

## Modified Files

[PR #3 files](https://github.com/Caayu/earthbound-native/pull/3/files) cover
runtime, tests, validation tools, skills and documentation. Local Windows
outputs are in `dist/win64-release/`, `local/evidence/v0.1.0/` and
`local/benchmarks/v0.1.0/`.

## Architectural Decisions

Existing [ADRs](decisions/README.md) apply. No new dependencies or abstractions.

## Tests & Checks Executed

Windows passed 27 Python tests and 18 CTest cases in each configuration.
All 16 offscreen checks passed and 16 live benchmarks completed. See
[local evidence](testing/evidence-v0.1.0-D.md) and
[Windows, Linux and macOS checks](https://github.com/Caayu/earthbound-native/pull/3/checks).
Only Windows has physical display measurements.

## Known Errors

[BUG-015](BUG_REGISTRY.md#bug-015) is open. Exclusive 3840×2160 at 75 Hz
with VSync 1 produced a median near 10 ms on the tested Windows host.
The cause is unknown. 60, 100 and 120 Hz tracked their targets.

## Blockers

`v0.2.0` has no authorization.

## Recommended Next Action

Keep `main` at the verified milestone until further instructions.

## Handoff Protocol

Follow [AGENTS.md](../AGENTS.md) and [ADR-0006](decisions/ADR-0006-multi-agent-interoperability.md).
