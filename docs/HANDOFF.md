# Cross-Agent Handoff

**Last updated 2026-12-17** · [ADR-0006](decisions/ADR-0006-multi-agent-interoperability.md)

## Current Branch & Commit

`feat/v0.2.0-native-execution-research` starts at `v0.1.0` (`bdc4439`).
Runtime revision `a55672e` precedes the documentation closeout.
See the [block history](STATUS.md).

## Stage Objective

Prove static translation to C++20 with original synthetic 65C816 programs.
[Build and run](../README.md#run-the-demo) to see the six sums and final state.

## Completed Work

- CMake generates C++ for the default `native` scene and three test listings.
  Inspect `build/win64-release/src/core/series.generated.cpp` to follow the loop.
- The Windows bundle is in `dist/v0.2.0-win64/` with a sibling
  `native-research-v0.2.0-win64.zip`. The older `dist/win64-release/`
  was preserved. Captures and raw measurements are under
  `local/evidence/v0.2.0/` and `local/benchmarks/v0.2.0/`.

## Work in Progress

All [local tasks](NEXT_TASKS.md) are complete. No push, PR, tag or release.

## Modified Files

Run `git diff --stat v0.1.0..HEAD` for the full inventory. Begin with the
[listing](../programs/series.txt), [generator](../tools/translate.py),
[CPU](../src/core/cpu.hpp) and [native tests](../tests/cpp/test_cpu.cpp).

## Architectural Decisions

[ADR-0007](decisions/ADR-0007-static-translation.md) records the fixed CPU
profile and separate RAM. See the [technical limits](../README.md#static-translation-and-limits).

## Tests & Checks Executed

[Evidence](testing/evidence-v0.2.0.md) records 32 Python tests, 24 CTest
cases in each Windows configuration, 21 fidelity checks and five CPU batches.

## Known Errors

[BUG-015](BUG_REGISTRY.md#bug-015) still affects 4K exclusive 75 Hz.

## Blockers

Linux and macOS execution awaits remote CI. No local blockers remain.

## Recommended Next Action

Run `git status -sb`, `git log -5 --oneline` and
`python tools/install_hooks.py --check`. Wait for authorization before remote
integration or another milestone.

## Handoff Protocol

Follow [AGENTS.md](../AGENTS.md) and [ADR-0006](decisions/ADR-0006-multi-agent-interoperability.md).
