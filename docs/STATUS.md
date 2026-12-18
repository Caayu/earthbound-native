# Project Status

**2026-12-17** — v0.3.0 SNES Runtime Integration on `main`, based on `1840c8b`.
See [ADR-0008](decisions/ADR-0008-snes-runtime.md).

| Block | Scope | Verification / commit |
| --- | --- | --- |
| 0 | Baseline and core selection | v0.2.0 Windows rerun, 32 Python, 24/24 Debug and Release. [License audit](audit/2026-12-17-snes-cores.md). `8c59fc7` |
| 1 | Interpreter, cartridge, PPU, SPC port upload, joypad and regional timing | 28/28 Windows Debug including four SNES cases. `018e7c8` |
| 2 | SDL file selection, video, sound, keyboard/gamepad and original Ribbons homebrew | 30/30 Windows Debug. Release dialog opened a Unicode path and Z changed a rendered color. `ed06e77` |
| 3 | Windows Release x64, licenses, guide and ZIP | 30/30 Release, 21/21 Classic checks, 7/7 hashes, NTSC/PAL after extraction. `3456e6b` |
| 4 | Local closeout | [Evidence](testing/evidence-v0.3.0.md) and [handoff](HANDOFF.md). `69323e5` |
| 5 | Black screen on paired SPC port writes | [BUG-016](BUG_REGISTRY.md#bug-016) reproduced with synthetic code. 30/30 Debug and Release. [Manual startup](testing/evidence-v0.3.0.md#paired-port-regression) reached active video and audio. `34de8b0` |
| 6 | Push to `origin/main` | [CI passed 6/6](https://github.com/Caayu/earthbound-native/actions/runs/50199661739) at `baa9d5f`, including the SPC fix. |

## Resume

Run `git status -sb` and `python tools/install_hooks.py --check`, then follow
[Next Tasks](NEXT_TASKS.md). To launch, run
`.\dist\v0.3.0-win64\earthbound-native.exe` and [choose a cartridge](PLAY.md).

## Previous milestones

[v0.2.0](testing/evidence-v0.2.0.md) closed at `1840c8b` after
[CI passed 6/6](https://github.com/Caayu/earthbound-native/actions/runs/50184449009).
[v0.1.0](testing/evidence-v0.1.0-D.md) is at `bdc4439`.
[BUG-015](BUG_REGISTRY.md#bug-015) remains open for 4K exclusive 75 Hz.
