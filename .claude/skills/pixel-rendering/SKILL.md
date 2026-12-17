---
name: pixel-rendering
description: >-
  Implement and verify classic pixel-art presentation per ADR-0002: integer
  scaling, nearest-neighbor sampling, optional 8:7 PAR correction, 4K output,
  and original procedural test patterns.
---

<!-- GENERATED ADAPTER: edit .agents/skills/pixel-rendering/SKILL.md and run `python tools/sync_agent_skills.py` -->

# Pixel Rendering

Strictly follow [ADR-0002](../../../docs/decisions/ADR-0002-initial-graphics-direction.md)
and [ADR-0005](../../../docs/decisions/ADR-0005-native-dependencies-and-vcpkg-baseline.md).

## Activation

- **Use when:** editing `src/presentation/`, `SDL_Renderer` presentation code in
  `src/platform/`, viewport/coordinate math, procedural demo scenes, HUD overlay,
  or presentation unit tests.
- **Skip when:** modifying build manifests, repository scripts, or governance docs.

## Procedure

1. **Keep geometry pure and integer-exact:** Compute `ViewportLayout` in
   `src/presentation/` from the logical framebuffer (`256x224`) and physical
   drawable size (`SDL_GetWindowSizeInPixels`, never logical points alone):
   - `Square1x1` (default): `scale = min(out_w / src_w, out_h / src_h)`,
     centered with `(out - dest) / 2` (e.g., `3840x2160` -> `9x` = `2304x2016` at
     `768, 72`).
   - `Par8x7` (optional toggle): largest integer vertical scale `scale_y` such
     that rounded width `round(src_w * scale_y * 8 / 7) <= out_w`, centered.
   - If the drawable is smaller than `256x224`, fall back cleanly to a centered
     aspect-preserving fit rectangle with `downscaled = true` (no zero/negative
     sizes or division by zero).
2. **Enforce sharp sampling:** Create the streaming texture as
   `SDL_PIXELFORMAT_ARGB8888` (`0xAARRGGBB`) and call
   `SDL_SetTextureScaleMode(..., SDL_SCALEMODE_NEAREST)` on both the main
   framebuffer texture and any HUD overlay texture. Clear the full output before
   presenting so letterbox/pillarbox bars stay clean.
3. **Verify coordinate round-trips:** Keep `window_to_drawable`,
   `drawable_to_framebuffer` (returning `std::nullopt` in letterbox margins),
   and `framebuffer_to_drawable_rect` exact and covered by unit tests.
4. **Use original procedural visuals only:** Generate calibration grids,
   1-pixel borders, checkerboards, color ramps, bitmap font glyphs, and demo
   animation strictly in memory.

## Constraints

- No forced bilinear blur, AI/ML upscaling, frame generation, or mandatory CRT,
  scanline, bloom, or post-processing shaders.
- Never load, embed, or screenshot original *EarthBound*/*Mother 2* sprites,
  tiles, fonts, or palettes.

## Acceptance Criteria

- Unit tests pass for 720p, 1080p, 1440p, 4K (`3840x2160` -> `9x`), odd sizes,
  downscale fallback, `Par8x7`, centering symmetry, and coordinate mapping.
- Live-window captures confirm sharp pixel edges, centered framing, and clean
  margins with zero clipping.
