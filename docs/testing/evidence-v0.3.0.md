# v0.3.0 SNES Runtime Integration — Windows x64

2026-12-17, local `main`. [Core selection](../audit/2026-12-17-snes-cores.md)
`8c59fc7`, runtime `018e7c8`, application `ed06e77`, packaging `3456e6b`.
The earlier [six CI jobs](evidence-v0.2.0.md#ci-closeout) apply to
`1840c8b` only. No remote v0.3.0 run.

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
[MIT](../../LICENSE). No retail images were executed.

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

## Bundle

`dist/snes-runtime-v0.3.0-win64.zip` is 1,178,320 bytes. SHA-256
`503be59d9472f85a8f439340b19bd38d1e35c61b60bf69d6d0fcb5e2af2872b2`.
EXE SHA-256 `64689b48654d95c8baac69bb68d6fb825602ee947cca84ec4164d03553996902`.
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
