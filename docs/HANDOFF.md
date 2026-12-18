# Cross-Agent Handoff

**Last updated 2026-12-17** · [ADR-0006](decisions/ADR-0006-multi-agent-interoperability.md)

## Current Branch & Commit

`origin/main` advanced to `baa9d5f` with the player at `ed06e77`, packaging
at `3456e6b` and the SPC startup fix at `34de8b0`. All six
[CI jobs](https://github.com/Caayu/earthbound-native/actions/runs/50199661739) passed.

## Stage Objective

Run user-selected SNES cartridges through a generic interpreter in the
existing Classic host while preserving the synthetic translator.

## Completed Work

- [v0.2.0 closed after CI](testing/evidence-v0.2.0.md). No tag or PR.
- [Player guide](PLAY.md) for the local `dist/v0.3.0-win64/` build and
  `dist/snes-runtime-v0.3.0-win64.zip`. Both include the
  [paired port fix](testing/evidence-v0.3.0.md#paired-port-regression).

## Work in Progress

[Acceptance](NEXT_TASKS.md) is complete. The Windows bundle remains local.
After the fix, a manual read-only launch produced active video and audio.
The [observations](testing/evidence-v0.3.0.md#paired-port-regression)
cover startup only.

## Modified Files

Run `git diff --stat 1840c8b..HEAD`. Start with the
[adapter](../src/snes/runtime.cpp), [app](../src/app/main.cpp),
[host](../src/platform/host.cpp) and [homebrew](../tests/snes_player.py).

## Architectural Decisions

[ADR-0008](decisions/ADR-0008-snes-runtime.md) scopes the filtered MIT core
and original SPC port protocol. The build needs GitHub access for the
initial dependency download in each preset.

## Tests & Checks Executed

[Windows evidence](testing/evidence-v0.3.0.md) covers the executable, bundle,
homebrew, keyboard, timing, synthetic audio and rendering checks.

## Known Errors

[BUG-015](BUG_REGISTRY.md#bug-015) remains open at 4K exclusive 75 Hz.
Cartridge RAM is volatile. No enhancement chips or full firmware behavior.

## Blockers

None for local Windows use. Physical gamepad behavior, full game compatibility
and interactive Linux/macOS display behavior remain unverified.

## Recommended Next Action

Run `git status -sb`, `git log -5 --oneline` and
`python tools/install_hooks.py --check`. To repeat the staged smoke test
use `python tests/snes_player.py dist/v0.3.0-win64/earthbound-native.exe 180`.
No subsequent milestone has been requested.

## Handoff Protocol

Follow [AGENTS.md](../AGENTS.md) and [ADR-0006](decisions/ADR-0006-multi-agent-interoperability.md).
