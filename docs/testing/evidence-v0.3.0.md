# v0.3.0 SNES Runtime Integration — Windows x64 and CI

2026-12-17, `main`. [Core selection](../audit/2026-12-17-snes-cores.md)
`8c59fc7`, runtime `018e7c8`, application `ed06e77`, packaging `3456e6b`.
The push to `origin/main` at `baa9d5f301efca7ebeb68a23d0731b7b4c31069c`
included the SPC fix. [GitHub Actions run 50199661739](https://github.com/Caayu/earthbound-native/actions/runs/50199661739)
passed all six jobs, including Debug and Release builds and CTest on
Windows, Ubuntu and macOS 15. The desktop observations below are from Windows.

## Build and compatibility

Run from the repository root. Both commands exited 0 with warnings as
errors. CTest completed 30/30 in Debug (2.53 s) and Release (1.76 s).

```powershell
$env:SDL_VIDEODRIVER='dummy'
$env:SDL_AUDIODRIVER='dummy'
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Debug -WarningsAsErrors -Test
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Release -WarningsAsErrors -Test -Stage -StageDir dist/v0.3.0-win64
```

[In-memory programs](../../tests/cpp/test_snes.cpp) and
[Ribbons](../../tests/snes_player.py) are original repository work under
[MIT](../../LICENSE). Automated checks use only original synthetic inputs.

| Case | Observed result |
| --- | --- |
| LoROM | Serial controller B changed CGRAM from black to red and back. Reset restarted the program. |
| HiROM | PAL with a 512-byte prefix produced blue through line 239. The clock emitted 50 steps over one simulated second at 144 Hz. |
| ExHiROM | A six MiB image started from the upper mapping and wrote red. |
| SPC and DSP | The 65C816 sent an original noise program to the SPC. The return port enabled red output and the DSP generated nonzero samples. |
| Invalid input | Missing files, invalid headers, unsupported chips, bad RAM size and out-of-range lengths rejected. Player capture arguments refused. |
| Ribbons | Mode 0 scrolling tiles in both regions. Unicode paths accepted. Source bytes unchanged and no adjacent files created. |

## Staged player

In a fresh Windows desktop shell with normal SDL drivers, each command below
exited 0. The player reported Direct3D 11, nearest sampling and version 0.3.0.
The experimental scene displayed 7 through 42 in 34 instructions. The
benchmark verified checksum 133169152 across 1048576 iterations.

```powershell
Push-Location dist/v0.3.0-win64
.\earthbound-native.exe --version
.\earthbound-native.exe --info-json
.\earthbound-native.exe --scene native --max-frames 120
.\earthbound-native.exe --benchmark-native
Pop-Location
python tests/snes_player.py dist/v0.3.0-win64/earthbound-native.exe 180
python tools/run_render_validation.py --skip-live
```

- With VSync disabled, the player reported 180 guest frames in 3.011 s
  NTSC and 3.628 s PAL. These are end-to-end loop checks including startup
  transients. The simulated periods are 16,639,267 and 19,997,209 ns.
- Separate Windows UI check with `earthbound-native.exe --max-frames 150`
  and an original temporary Ribbons file. Selected the Unicode filename
  through the system dialog. Client-only PrintWindow readback found four
  colors. Sending Z changed the backdrop from RGB 000052 to FF0052.
  Releasing Z restored the colors. Exit 0 after 150 frames.
- 21/21 offscreen Classic checks passed from 1080p through 8K, including
  square and 8:7 cases and matching logical hashes. See local
  `local/benchmarks/v0.3.0/summary.json`. Physical scanout, a physical
  gamepad and speaker output were not measured. [BUG-015](../BUG_REGISTRY.md#bug-015)
  remains open for 4K exclusive 75 Hz.

## Paired port regression

[BUG-016](../BUG_REGISTRY.md#bug-016) reproduced in Release before the
fix. The new 16-bit transfer case returned opaque black instead of red
and all audio samples were zero. CTest exited 8 (29/30 passed, build
helper exit 1). With the SPC timing correction the following exited 0.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Release -WarningsAsErrors -Test -SkipConfigure
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Debug -WarningsAsErrors -Test -SkipConfigure
ctest --preset win64-release -R "SPC upload" --output-on-failure
```

Release passed 30/30 in 1.65 s, Debug 30/30 in 2.15 s and the focused
test passed 1/1. In two live 70-frame runs of the updated staged EXE
with temporary synthetic programs, the client center was red after
paired 16-bit and consecutive 8-bit writes. Both exited 0.

Separate manual observation after the fix, outside the automated suites.
Opened the user-supplied local cartridge read-only in a temporary diagnostic
build of the player. The display was active at frame 60. A blank interval
around frame 720 resolved by frame 840 with both video and audio active.
The session exited 0 at 1440 frames. No images, audio, memory contents,
states or game data were recorded. The packaged Release was then launched
interactively. This verifies startup only.

## Bundle

After BUG-016, `dist/snes-runtime-v0.3.0-win64.zip` is 1,178,370 bytes. SHA-256
`8decd93875e5bc253c5cbdd22c150f13f135d903b4822ddd2ef554891cb5a88b`.
EXE SHA-256 `ac3817c529eac8bfe6a8eb87256227f10936d7abd8d96f4a0159184b9ae81110`.
Python stdlib checks verified ZIP CRC, both AMD64 PE headers, exactly eight
entries and all seven manifest hashes before and after extraction. The
extracted player passed `--version` and both Ribbons regions at 60 frames.
The ZIP includes SDL3, the guide and license notices. No ROMs or firmware.

## Repository checks

The following commands exited 0. Security guards reported zero violations,
all 11 skills were synchronized and valid, links resolved and 32 Python
tests passed. The ignored local ROM retained its size and modification
timestamp. No ROM contents were needed for this check.

```powershell
python tools/install_hooks.py --check
python tools/check_staged.py --tracked --repo-root . --json
python tools/check_staged.py --staged --json
python tools/check_docs_links.py --repo-root .
python tools/sync_agent_skills.py --repo-root . --check
python tools/check_skills.py --repo-root .
python -m unittest discover -s tests -v
git ls-files -s -- .githooks/pre-commit
git ls-files --eol -- .githooks/pre-commit
git check-ignore -v -- 'EarthBound (USA).sfc'
Get-Item -LiteralPath 'EarthBound (USA).sfc' | Select-Object Length,LastWriteTimeUtc
```
