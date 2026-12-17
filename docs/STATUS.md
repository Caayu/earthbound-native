# Project Status

**2026-12-17** — Native Execution Research on `feat/v0.2.0-native-execution-research`,
based on tag `v0.1.0` at `bdc4439`. See [ADR-0007](decisions/ADR-0007-static-translation.md).

| Block | Scope | Verification / commit |
| --- | --- | --- |
| 0 | Branch and scope | Tag and HEAD matched, hooks active. `19b0888` |
| 1 | Translator, CPU, build and series | 5 Python cases, Debug compiled with /WX, baseline 18/18. `847b638` |
| 2 | Native execution checks | 22/22 Debug and Release including exhaustive ADC. `796f6e2` |
| 3 | SDL3 demo, CPU benchmark and CI | Windows x64 24/24 twice, 21/21 fidelity, 5 verified batches. `a55672e` |
| 4 | Windows bundle, evidence and handoff | [Local closeout](testing/evidence-v0.2.0.md). Remote CI pending. |

## Resume

Run `git status -sb` and `python tools/install_hooks.py --check`, then review
the [handoff](HANDOFF.md). All [local tasks](NEXT_TASKS.md) are complete.
No later milestone is approved.

## Previous milestone

[PR #3](https://github.com/Caayu/earthbound-native/pull/3) consolidated
[v0.1.0](testing/evidence-v0.1.0-D.md). [BUG-015](BUG_REGISTRY.md#bug-015)
remains open for 4K exclusive fullscreen at 75 Hz.
