---
name: fidelity-testing
description: >-
  Verify pixel-exact Classic rendering (integer scaling up to 8K, optional 8:7
  PAR, zero blur/shimmering/tearing, deterministic hashes) and future local ROM
  differential checks using original or synthetic fixtures only.
---

<!-- GENERATED ADAPTER: edit .agents/skills/fidelity-testing/SKILL.md and run `python tools/sync_agent_skills.py` -->

# Fidelity Testing

Follow IP/fixture rules in [AGENTS.md](../../../AGENTS.md) and rendering rules in
[ADR-0002](../../../docs/decisions/ADR-0002-initial-graphics-direction.md).

## Activation

- **Use when:** validating pixel scaling (`1080p`, `1440p`, `4K`, `8K`), `8:7`
  PAR correction, motion/tear-bar tests, deterministic capture hashes, or
  editing visual-regression validators and future differential tests.
- **Skip when:** updating CMake presets, CI YAML syntax, or governance files.

## Procedure

1. **Use strictly original procedural fixtures:** Capture deterministic frames
   (`--deterministic-ticks <N> --no-hud`) of `Calibration`, `Grid`, and `Motion`
   scenes. Never load, screenshot, or hash proprietary game sprites or ROMs in
   automated suites.
2. **Verify zero blur and zero shimmering:** Confirm `SDL_SCALEMODE_NEAREST` is
   active on every texture, every viewport pixel belongs strictly to the scene's
   discrete palette (zero interpolated intermediate colors), every `Square1x1`
   texel occupies a uniform `S x S` block (`0` intra-block mismatches), and
   every `Par8x7` scanline band is identical vertically (`0` vertical
   mismatches) with DAR error within tolerance.
3. **Verify cross-resolution regression invariance:** Reconstruct the `256x224`
   logical framebuffer from `1080p`, `1440p`, `4K`, and `8K` captures at the
   same tick and confirm identical SHA-256 hashes.
4. **Verify tearing honestly:** Check sweeping vertical tear bars for zero
   horizontal split in readback frames, confirm `actual_vsync >= 1` for
   tear-free modes and frame pacing locked to display vblank, and explicitly
   note when physical scanout was not verified with an external high-speed camera.
5. **Keep captures local and distinguish offscreen vs. physical:** Store BMP/PNG
   captures under git-ignored `local/evidence/`. State clearly when a target
   (such as `8K` `7680x4320`) was validated via GPU offscreen render target
   rather than a physical panel.

## Constraints

- Never commit `.bmp` or `.png` screenshots without an explicit ADR allowlist.
- Never silently mask pixel mismatches with perceptual fuzz thresholds when
  nearest-neighbor exactness is required.

## Acceptance Criteria

- Automated fidelity checks report `0` palette violations, `0` intra-block
  mismatches (`1:1`), `0` vertical scanline mismatches (`8:7`), `0` tear splits,
  and matching reconstructed `256x224` SHA-256 across all tested resolutions.
- Visual evidence previews are inspected and recorded in the milestone evidence
  file while remaining git-ignored.
