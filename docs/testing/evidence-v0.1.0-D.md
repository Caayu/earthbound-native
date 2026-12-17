# Verification Evidence — `v0.1.0-D`

- **Date:** 2026-12-17
- **Branch:** `feat/v0.1.0-d-classic-rendering-validation` (branched from `main` at `ffd4bd3`, [PR #3](https://github.com/Caayu/earthbound-native/pull/3))
- **Prior milestone closeout:** `v0.1.0-C` merged via PR #2 (`https://github.com/Caayu/earthbound-native/pull/2`) into `main` at `ffd4bd3` after fixing `VCPKG_ROOT` shell resolution (`f0c4da5`) and consolidating macOS into a single `macos-15` arm64 job (`04ef079`, bypassing `macos-26-arm64` runner-pool queue timeouts). Final PR #2 run `50169375444` passed **6/6** in `3m40s`: `Verify (ubuntu-latest, 3.10)` `15s`, `Verify (ubuntu-latest, 3.12)` `13s`, `Verify (windows-latest, 3.12)` `41s`, `Native C++20 (ubuntu-latest)` `1m3s`, `Native C++20 (windows-latest)` `1m35s`, `Verify & Native C++20 (macos-15)` `3m20s`.
- **Environment:** Windows x64 (PowerShell 5.1), `direct3d11` (`max_texture_size = 16384`, `SDL_SCALEMODE_NEAREST = true`), physical panel native `3840x2160@120Hz` (200% DPI scaling; max mode `4096x2160`), MSVC `14.52.37025` (`cl 19.52.37029`), CMake `4.3.4`, Ninja `1.13.2`, `SDL3` `3.4.16#1`, `Catch2` `3.16.0`, Python `3.15.2` (stdlib only).
- **Original 0.1.0-d Release binary (sections 1–4):** `dist/win64-release/earthbound-native.exe` (`119,808` bytes, SHA-256 `992d15976e1abee704c9d4755f08c59e15afb87e06e3573df2f035135a8be317`), verified against `dist/win64-release/SHA256SUMS.txt` alongside `SDL3.dll`, `LICENSE`, `THIRD_PARTY_NOTICES.md`, and `licenses/sdl3-copyright.txt`.

## 1. Executed Build, Test & Guard Commands

| # | Command | Exit Code | Result Summary |
| --- | --- | --- | --- |
| 1 | `tools/build_win64.ps1 -Config Debug -SkipConfigure -Test` (`/WX` active) | `0` | 0 warnings; `ctest --preset win64-debug`: **18/18 passed** in `0.76s` (`17` `ebn_unit_tests` + `ebn_host_tests` under `SDL_VIDEODRIVER=dummy`). |
| 2 | `tools/build_win64.ps1 -Config Release -SkipConfigure -Test -Stage` (`/WX` active) | `0` | 0 warnings; `ctest --preset win64-release`: **18/18 passed** in `0.57s`; staged `dist/win64-release/` (version `0.1.0-d`). |
| 3 | `python tools/run_render_validation.py` (duration `50s`) | `0` | `summary.json` `ok=True`: **16/16** GPU offscreen fidelity checks (`1080p`–`8K`, `1:1` & `8:7`) + 1 repeat 4K capture + **16/16** live real-window benchmarks. |
| 4 | Post-`@`-glyph rebuild recheck: `bdr-4k-vs1-1x1-mot` + `check_render_fidelity.py` | `0` | HUD `@` verified visually; `[fidelity] OK`; `120.00 FPS`, `P50=8.33ms`, `P95=8.41ms`, `P99=8.53ms`, `max=8.59ms`, `jitter=0.19ms`, `0` spikes (`>1.5x`). |
| 5 | `fs-4k-75hz-vs1` recheck with `--warmup-frames 60` (`fs-4k-75hz-vs1-w60.json`) | `0` | `display_refresh_hz=75.0`, `fps=91.46`, `P50=10.02ms`, `P95=13.38ms`, `P99=13.45ms`, `max=13.53ms` (see Limitations #3). |
| 6 | Inline Python `SHA256SUMS.txt` & header-isolation check | `0` | All 5 staged files matched SHA-256; zero `<SDL3/>`, `<windows.h>`, or `<unistd.h>` includes outside `src/platform/*.cpp`. |
| 7 | `python tools/install_hooks.py --check` | `0` | `OK: core.hooksPath is configured to '.githooks'.` |
| 8 | `python tools/sync_agent_skills.py --repo-root . --check` | `0` | `11/11` skills in sync across `.claude/skills/` (zero symlinks). |
| 9 | `python tools/check_skills.py --repo-root .` | `0` | `11/11` canonical skills + `AGENTS.md`, `CLAUDE.md`, `GEMINI.md`, `docs/HANDOFF.md`, `.claude/settings.json`, `.codex/config.toml` passed. |
| 10 | `python tools/check_docs_links.py --repo-root .` | `0` | Verified on final closeout commit (zero broken links or anchors). |
| 11 | `python tools/check_staged.py --tracked --repo-root . --json` | `0` | Verified on final closeout commit (`violation_count: 0`). |
| 12 | `python -m unittest discover -s tests -v` | `0` | **27/27 passed** (`test_render_fidelity.py` added; synthetic fixtures only). |
| 13 | `codex debug prompt-input "ping"` (`codex-cli 0.178.0`) | `0` | Confirmed `AGENTS.md` + **11/11** skills discovered with zero stderr warnings. |
| 14 | `python tools/verify_rom.py` | `0` | Local `EarthBound (USA).sfc` (`3,145,728` bytes, `SNES Checksum 0x4048`, `Matches Expected: PASS`, untouched and git-ignored). |

## 2. Pixel-Exact GPU Offscreen Fidelity Matrix (`1080p`–`8K`)

Every row below checked **100% of pixels** with `tools/check_render_fidelity.py`
(`palette_violations = 0`, `vertical_mismatches = 0`, `horizontal_mismatches = 0`,
`margin_mismatches = 0`, `corners_ok = True`, and `tear_mismatches = 0` on all
`Motion` rows). Raw JSON stored in git-ignored `local/benchmarks/v0.1.0-d/summary.json`.

| Capture Tag | Aspect | Scale | Viewport (`x,y WxH`) | DAR Error | Reconstructed `256x224` SHA-256 (prefix) | Status |
| --- | --- | --- | --- | --- | --- | --- |
| `offscreen-1920x1080-1x1-calibration-t42` | `1:1` | `4x` | `448,92 1024x896` | `0.000000` | `962e2b7a0209` | PASS |
| `offscreen-2560x1440-1x1-calibration-t42` | `1:1` | `6x` | `512,48 1536x1344` | `0.000000` | `962e2b7a0209` | PASS |
| `offscreen-3840x2160-1x1-calibration-t42` | `1:1` | `9x` | `768,72 2304x2016` | `0.000000` | `962e2b7a0209` | PASS |
| `offscreen-7680x4320-1x1-calibration-t42` | `1:1` | `19x` | `1408,32 4864x4256` | `0.000000` | `962e2b7a0209` | PASS |
| `offscreen-1920x1080-8x7-calibration-t42` | `8:7` | `4x` | `375,92 1170x896` | `0.000244` | `962e2b7a0209` | PASS |
| `offscreen-2560x1440-8x7-calibration-t42` | `8:7` | `6x` | `402,48 1755x1344` | `0.000244` | `962e2b7a0209` | PASS |
| `offscreen-3840x2160-8x7-calibration-t42` | `8:7` | `9x` | `603,72 2633x2016` | `0.000054` | `962e2b7a0209` | PASS |
| `offscreen-7680x4320-8x7-calibration-t42` | `8:7` | `19x` | `1060,32 5559x4256` | `0.000026` | `962e2b7a0209` | PASS |
| `offscreen-1920x1080-1x1-grid-t0` | `1:1` | `4x` | `448,92 1024x896` | `0.000000` | `e39a9fd75d76` | PASS |
| `offscreen-3840x2160-1x1-grid-t0` | `1:1` | `9x` | `768,72 2304x2016` | `0.000000` | `e39a9fd75d76` | PASS |
| `offscreen-7680x4320-1x1-grid-t0` | `1:1` | `19x` | `1408,32 4864x4256` | `0.000000` | `e39a9fd75d76` | PASS |
| `offscreen-1920x1080-1x1-motion-t35` | `1:1` | `4x` | `448,92 1024x896` | `0.000000` | `e53bfd6227b8` | PASS |
| `offscreen-3840x2160-1x1-motion-t35` | `1:1` | `9x` | `768,72 2304x2016` | `0.000000` | `e53bfd6227b8` | PASS |
| `offscreen-3840x2160-1x1-motion-t36` | `1:1` | `9x` | `768,72 2304x2016` | `0.000000` | `615a2491bd51` | PASS |
| `offscreen-7680x4320-1x1-motion-t35` | `1:1` | `19x` | `1408,32 4864x4256` | `0.000000` | `e53bfd6227b8` | PASS |
| `offscreen-3840x2160-8x7-motion-t35` | `8:7` | `9x` | `603,72 2633x2016` | `0.000054` | `e53bfd6227b8` | PASS |

- **Full golden reconstructed `256x224` SHA-256 hashes (cross-resolution + repeat 4K capture):**
  - `calibration-t42`: `962e2b7a0209ffb320c4daf87ba26506a13661a708286bb6062db7c75e8bbac6` (9/9 identical)
  - `grid-t0`: `e39a9fd75d762d908ecc8a3ba8233cc9e6fc602b7aae35ac850951d7c056e5fe` (3/3 identical)
  - `motion-t35`: `e53bfd6227b895653a628609339bc5b9a97e69ddbc9c757cd3c9e4c6a0135e0a` (4/4 identical)
  - `motion-t36`: `615a2491bd5161d73efd2fb27139530b068f8ed1a81723550302b67aaf6e8734` (distinct consecutive tick)
- **Visual preview PNGs (git-ignored, under `local/evidence/v0.1.0-d/`):**
  `offscreen-1920x1080-1x1-calibration-t42.png`, `offscreen-2560x1440-1x1-calibration-t42.png`,
  `offscreen-3840x2160-1x1-calibration-t42.png`, `offscreen-7680x4320-1x1-calibration-t42.png`,
  `offscreen-3840x2160-8x7-calibration-t42.png`, `offscreen-7680x4320-8x7-calibration-t42.png`,
  `offscreen-3840x2160-1x1-grid-t0.png`, `offscreen-3840x2160-1x1-motion-t35.png`,
  `live-win-720p-vs1-cal.png`, `live-bdr-4k-vs1-1x1-cal.png`, and `live-bdr-4k-vs1-1x1-mot.png`.

## 3. Live Real-Window Frametime Benchmarks (`direct3d11`, Release)

Warmup: `30` positive frames discarded per run (16-run matrix in `summary.json`,
plus isolated rechecks noted below). Percentiles use nearest-rank `ceil(p * N) - 1`.

| Tag | Output & Mode | VSync | `N` | FPS | P50 (ms) | P95 (ms) | P99 (ms) | Max (ms) | `>1.5x` Budget |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `win-1080p-vs1-cal` | `1920x1080@120Hz` WIN | `1` | `180` | `120.0` | `8.33` | `8.40` | `8.47` | `8.48` | `0` |
| `win-720p-vs1-cal` | `1280x720@120Hz` WIN | `1` | `180` | `120.0` | `8.33` | `8.39` | `8.49` | `8.59` | `0` |
| `win-720p-vs0-cal` | `1280x720@120Hz` WIN | `0` | `180` | `3054.3` | `0.31` | `0.42` | `0.57` | `0.58` | `0` |
| `bdr-4k-vs1-1x1-cal` | `3840x2160@120Hz` BDR | `1` | `180` | `120.0` | `8.33` | `8.40` | `8.50` | `8.50` | `0` |
| `bdr-4k-vs1-8x7-cal` | `3840x2160@120Hz` BDR | `1` | `180` | `120.0` | `8.33` | `8.40` | `8.46` | `8.51` | `0` |
| `bdr-4k-vs1-1x1-mot` | `3840x2160@120Hz` BDR | `1` | `180` | `119.3` | `8.33` | `8.42` | `8.52` | `16.72` | `1` |
| `bdr-4k-vs1-1x1-mot` *(recheck)* | `3840x2160@120Hz` BDR | `1` | `180` | `120.0` | `8.33` | `8.41` | `8.53` | `8.59` | `0` |
| `bdr-4k-vs2-1x1-cal` | `3840x2160@120Hz` BDR | `2` | `120` | `60.0` | `16.66` | `16.87` | `16.91` | `16.91` | `0` |
| `bdr-4k-vs0-1x1-cal` | `3840x2160@120Hz` BDR | `0` | `180` | `2566.1` | `0.38` | `0.45` | `0.59` | `0.74` | `0` |
| `fs-1080p-60hz-vs1` | `1920x1080@60Hz` FS | `1` | `120` | `60.0` | `16.68` | `16.84` | `17.09` | `17.11` | `0` |
| `fs-1080p-120hz-vs1` | `1920x1080@120Hz` FS | `1` | `180` | `119.9` | `8.34` | `8.42` | `8.52` | `8.53` | `0` |
| `fs-1440p-60hz-vs1` | `2560x1440@60Hz` FS | `1` | `120` | `59.9` | `16.68` | `16.87` | `16.95` | `16.99` | `0` |
| `fs-1440p-120hz-vs1` | `2560x1440@120Hz` FS | `1` | `180` | `120.0` | `8.34` | `8.41` | `8.55` | `8.58` | `0` |
| `fs-4k-60hz-vs1` | `3840x2160@60Hz` FS | `1` | `120` | `60.0` | `16.66` | `16.78` | `16.85` | `16.88` | `0` |
| `fs-4k-75hz-vs1` | `3840x2160@75Hz` FS | `1` | `180` | `92.8` | `10.02` | `13.40` | `13.49` | `13.49` | `0` |
| `fs-4k-100hz-vs1` | `3840x2160@100Hz` FS | `1` | `180` | `100.0` | `10.00` | `10.08` | `10.24` | `10.26` | `0` |
| `fs-4k-120hz-vs1` | `3840x2160@120Hz` FS | `1` | `180` | `120.0` | `8.33` | `8.41` | `8.55` | `8.62` | `0` |

## 4. Known Limitations & Honest Scope Notes

1. **8K (`7680x4320`) physical panel:** The host display tops out at `4096x2160`.
   8K (`19x` = `4864x4256` `1:1` and `5559x4256` `8:7`) was validated via `Catch2`
   and real `direct3d11` GPU offscreen render targets (`SDL_TEXTUREACCESS_TARGET`),
   not an 8K physical HDMI/DP panel.
2. **Physical scanout tearing:** Readback (`SDL_RenderReadPixels`) verified zero
   in-frame blur, shimmer, or tear splits; tear-free presentation relies on active
   `SDL_SetRenderVSync(1)` / `actual_vsync = 1` (and DWM composition in windowed /
   borderless modes) plus locked vblank intervals. No external high-speed camera
   was used to photograph physical panel scanout.
3. [BUG-015](../BUG_REGISTRY.md#bug-015) remains open. At 4K and 75 Hz, the
   30-frame warmup yielded P95/P99 of 13.40/13.49 ms. With 60 warmup frames
   and 150 measured frames the values were 13.38/13.45 ms. Both medians
   were 10.02 ms against a 13.33 ms target. The cause is unknown.
4. **Single DWM vblank miss in `bdr-4k-vs1-1x1-mot`:** The initial sweep recorded
   1 frame at `16.72 ms` (`2x` `8.33 ms`) in borderless mode during rapid sequential
   launches; the isolated recheck and exclusive fullscreen `fs-4k-120hz-vs1` both
   recorded `0` spikes.

## 5. Consolidated v0.1.0

The CLI and window title now match CMake and vcpkg. The following Windows
PowerShell commands ran from the repository root unless indicated.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Debug -WarningsAsErrors -Test
powershell -NoProfile -ExecutionPolicy Bypass -File tools/build_win64.ps1 -Config Release -WarningsAsErrors -Test -Stage
Push-Location dist/win64-release
.\earthbound-native.exe --version
.\earthbound-native.exe --mode windowed --width 1280 --height 720 --scene motion --hud --max-frames 120
Pop-Location
python tools/run_render_validation.py --evidence-dir local/evidence/v0.1.0 --bench-dir local/benchmarks/v0.1.0
.\dist\win64-release\earthbound-native.exe --mode fullscreen --width 3840 --height 2160 --refresh-hz 75 --vsync-interval 1 --scene calibration --aspect square --hud --warmup-frames 60 --max-frames 210 --benchmark-json local/benchmarks/v0.1.0/fs-4k-75hz-vs1-w60.json
```

- All commands exited 0. Debug passed 18/18 in 0.83 s and Release passed
  18/18 in 0.64 s. The staged demo reported `EarthBound Native 0.1.0` and
  exited after 120 frames. `Get-FileHash -Algorithm SHA256` matched all five
  manifest entries. The staged executable hash was
  `286a9eb388d264d9e8d637c164e01c96d2ed42ed229ce290dbbc2c7e62d08b34`.
- In 52.6 s the validation suite passed all 16 offscreen cases and completed
  16 live runs. The reconstructed hashes matched section 2. The 720p window
  preview showed the centered calibration chart, corner markers and HUD.
- The 75 Hz anomaly recurred in both runs. See [BUG-015](../BUG_REGISTRY.md#bug-015)
  for measured values and reproduction. The same 4K sweep measured medians of
  16.66, 10.00 and 8.34 ms at 60, 100 and 120 Hz respectively. Raw data is
  in `local/benchmarks/v0.1.0/`, separate from the `v0.1.0-d` measurements.

At `bd4f980` the hook, tracked guard, link and skill checks and Python suite
(commands 7–12 above) exited 0. The suite passed 27/27 in 23.238 s.
`python tools/check_staged.py --staged --json` exited 0 with no violations.

[PR #3 checks](https://github.com/Caayu/earthbound-native/pull/3/checks) record
the final CI results. Run `gh pr checks 3` to verify all six jobs (exit 0).
The [workflow](../../.github/workflows/ci.yml) runs Python 3.10 and 3.12 on
Linux and 3.12 on Windows and macOS. Native jobs build and test Debug and
Release with warnings as errors and the SDL dummy driver on all three systems.
