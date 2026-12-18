# Next Tasks

## v0.2.0 closeout

- [x] Verify all six GitHub Actions jobs for `1840c8b`. Run
  `gh run list --commit 1840c8bf7c72c28e3e948e7dd6551d6cc9447f38`
  and expect a successful CI run. [Evidence](testing/evidence-v0.2.0.md).

## v0.3.0 — SNES Runtime Integration

- [x] Verify upstream licenses and pin the selected core. Compare
  `git show HEAD:LICENSE.txt` at the [audited revision](audit/2026-12-17-snes-cores.md)
  with the MIT notice and verify the archive SHA-256.
- [x] Run `powershell -File tools/build_win64.ps1 -Config Debug -WarningsAsErrors -Test`.
  Expect green CTest coverage of original homebrew, cartridge validation,
  CPU, PPU, SPC/DSP, joypad, timing and the `snes_player` CLI smoke test.
- [x] Run `powershell -File tools/build_win64.ps1 -Config Release -WarningsAsErrors -Test -Stage -StageDir dist/v0.3.0-win64`.
  Expect all tests green and a working x64 player with licenses and hashes.
- [x] Run the [standard checks](testing/README.md#standard-commands), expect
  clean exits, verify the staged player with original software, document
  controls, limits and evidence, and refresh the [handoff](HANDOFF.md).
- [x] Reproduce a black screen during a 16-bit SPC transfer. Run
  `ctest --preset win64-release -R "SPC upload" --output-on-failure`
  and expect a red pixel and nonzero audio for both port write sequences.

[Windows acceptance](testing/evidence-v0.3.0.md) covers this local delivery.
No further milestone or remote integration is scheduled.
