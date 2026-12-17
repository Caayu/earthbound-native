# v0.2.0 Native Execution Research · Windows and CI evidence

2026-12-17 · `feat/v0.2.0-native-execution-research` · base `v0.1.0`
(`bdc4439`). Scope `19b0888`, translator `847b638`, native tests `796f6e2`,
demo and benchmark `a55672e`. Windows x64, Ryzen 7 5800X, MSVC 14.52.37025,
Ninja, SDL3 3.4.16#1, Catch2 3.16.0. The [profile and limits](../../README.md#static-translation-and-limits)
apply throughout. All commands below exited 0. Times are representative local
runs.

## CI closeout

On 2026-12-17 the following commands exited 0. [Run 50184449009](https://github.com/Caayu/earthbound-native/actions/runs/50184449009)
completed in 4m00s at `1840c8bf7c72c28e3e948e7dd6551d6cc9447f38`.
All six jobs succeeded, including Python verification on Ubuntu 3.10/3.12
and Windows 3.12, Debug and Release on Windows and Ubuntu, and combined
verification and both native builds on macOS 15. Milestone closed.

```powershell
gh workflow run ci.yml --ref feat/v0.2.0-native-execution-research
gh run list --commit 1840c8bf7c72c28e3e948e7dd6551d6cc9447f38
gh run view 50184449009 --json status,conclusion,headSha,url
```

## Translation and execution

```powershell
python -m unittest discover -s tests -p test_translate.py -v
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Debug -WarningsAsErrors -Test
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Release -WarningsAsErrors -Test -Stage -StageDir dist/v0.2.0-win64
```

- Translator 5/5 in 0.067 s. The intentional unsupported-opcode subprocess
  returned 1, named the listing, address `$8002` and opcode `$22`, and emitted
  no C++ file.
- CTest 24/24 Debug (1.26 s) and 24/24 Release (0.87 s) with warnings as errors.
  CMake generated and compiled four functions. Native tests compared the full
  65,536-byte memory image and CPU state, checked both forward branch paths,
  a backward loop, zero budget, infinite loop, byte wrap and final PC.
  Signed and unsigned reference calculations covered all 131,072 ADC inputs.
- SDL dummy-driver tests exercised both host and native scene. The benchmark
  test checked completion, instruction count, positive duration and checksum.
  These tests use original listings. They do not establish hardware equivalence.

## Staged executable

```powershell
New-Item -ItemType Directory -Force local/evidence/v0.2.0,local/benchmarks/v0.2.0
Push-Location dist/v0.2.0-win64
Get-Content SHA256SUMS.txt | ForEach-Object {
    $hash, $path = $_ -split '  ', 2
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $path).Hash -ne $hash) { throw $path }
    Write-Output "OK $path $hash"
}
./earthbound-native.exe --version
if ($LASTEXITCODE) {exit 1}
./earthbound-native.exe --scene native --max-frames 120 --capture-bmp ../../local/evidence/v0.2.0/native.bmp
if ($LASTEXITCODE) {exit 1}
Pop-Location
python tools/check_render_fidelity.py local/evidence/v0.2.0/native.bmp --scene native --expected-size 1280x720 --preview-png local/evidence/v0.2.0/native.png --preview-step 1
```

The five payload hashes matched. Executable SHA-256
`35c6203a07fca043813d9f5bc5384a0228668caa6bb0e6be789aba6e221ba359`.
The local ZIP `dist/native-research-v0.2.0-win64.zip` contains the payload
and manifest. Python zipfile CRC and SHA-256 checks of the archived files passed.

Version `0.2.0`, partials `7 14 21 28 35 42`, A=42, 34 instructions.
The first development capture lacked the standard corner markers. Restoring
them fixed the alignment check. The final live 1280×720 capture passed at
3× integer scale. Visual inspection confirmed the six bars, labels, register
values and unobstructed corners in `local/evidence/v0.2.0/native.png`.

## Native throughput

```powershell
1..5 | ForEach-Object {
    $result = ./dist/v0.2.0-win64/earthbound-native.exe --benchmark-native
    if ($LASTEXITCODE) {exit 1}
    $result | Set-Content -Encoding ascii "local/benchmarks/v0.2.0/cpu-$_.json"
    $result
}
```

Each process excluded 4,096 warmup calls and timed 1,048,576 calls with
`steady_clock`. Input bytes cycle through 0–255. Six additions modulo 256
visit each even output twice per 256 inputs, so the expected sum is 127 per
call on average. All five checksums were 133,169,152.

| Local JSON | Total ns | ns per program |
| --- | ---: | ---: |
| cpu-1.json | 20540200 | 19.589 |
| cpu-2.json | 20822300 | 19.858 |
| cpu-3.json | 19272100 | 18.379 |
| cpu-4.json | 19219600 | 18.329 |
| cpu-5.json | 19032900 | 18.151 |

Median batch mean **18.379 ns** for 34 guest instructions. This includes CPU
initialization, input writes, budget and completion checks, checksum and loop
overhead. RAM is reused. Translation, compilation, SDL and presentation are
excluded. The result describes one optimized synthetic workload on this host.
No cycle accuracy, speedup over an interpreter or game performance is inferred.

## Rendering regression and separate frame timing

```powershell
python tools/run_render_validation.py
./dist/v0.2.0-win64/earthbound-native.exe --mode fullscreen --width 3840 --height 2160 --refresh-hz 75 --vsync-interval 1 --scene calibration --aspect square --hud --warmup-frames 60 --max-frames 210 --benchmark-json local/benchmarks/v0.2.0/fs-4k-75hz-vs1-w60.json
if ($LASTEXITCODE) {exit 1}
./dist/v0.2.0-win64/earthbound-native.exe --scene native --warmup-frames 30 --max-frames 210 --benchmark-json local/benchmarks/v0.2.0/window-native.json
if ($LASTEXITCODE) {exit 1}
```

Direct3D 11, nearest sampling. The matrix completed in about 50 s with 21/21
offscreen checks and 16 live runs. The native scene reconstructed to SHA-256
`bfaf85a07d24d21ed3b64f442ed5726c128b71909cc474fe269bb8f70f39bd9a`
at 1080p, 1440p, 4K and 8K square and at 4K with 8:7 PAR. No palette,
block, scanline or tear-bar violations were reported. 8K used a GPU target.
Physical scanout was not independently measured.

The separate native window run (`window-native.json`) presented a cached
result at 1280×720, 120 Hz, requested/actual VSync 1. After 30 warmup frames,
180 measured frames yielded 120.01 FPS, mean 8.333 ms, min 8.156 ms,
P50/P95/P99 8.335/8.458/8.582 ms, max 8.593 ms and P99−P50 0.247 ms.
Zero intervals exceeded 1.5× the 8.333 ms budget. The 75 Hz fullscreen
calibration runs still reproduce [BUG-015](../BUG_REGISTRY.md#bug-015).
Raw results are local under `local/benchmarks/v0.2.0/`, including `summary.json`.

## Repository checks

```powershell
python tools/install_hooks.py --check
python tools/check_staged.py --staged --json
python tools/check_staged.py --tracked --repo-root . --json
python tools/check_docs_links.py --repo-root .
python tools/sync_agent_skills.py --repo-root . --check
python tools/check_skills.py --repo-root .
python -m unittest discover -s tests -v
git ls-files -s -- .githooks/pre-commit 'EarthBound (USA).sfc'
git ls-files --eol -- .githooks/pre-commit
git check-ignore -v 'EarthBound (USA).sfc' dist/v0.2.0-win64/earthbound-native.exe
Get-Item -LiteralPath 'EarthBound (USA).sfc' | Format-List Length,LastWriteTimeUtc
```

Python 32/32 (22.213 s), active hook mode 100755 and LF, zero staged or
tracked violations, links valid, all 11 skills validated and synchronized.
The local ROM stayed ignored and untracked with unchanged size and timestamp.
No ROM data was used for translation, execution or testing.
