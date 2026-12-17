# ADR-0002: Initial Graphics Direction

- **Status:** Accepted
- **Date:** 2026-12-17
- **Milestone:** `v0.1.0-A`

## Context

Establishing a clear initial presentation target prevents premature scope creep
into shaders, AI upscaling, or post-processing before the core architecture and
minimal native host exist.

## Decision

The initial rendering direction is **classic, faithful pixel-art presentation**
with the following requirements:

- **Integer scaling:** Crisp integer multiplication of the base framebuffer
  (e.g., for standard 256x224 output on a 3840x2160 4K display, up to 9x = 2304x2016
  without fractional shimmer).
- **Nearest-neighbor sampling:** Sharp texel sampling with no forced bilinear blur.
- **Optional aspect ratio correction:** User-selectable correction (e.g., 8:7 PAR /
  4:3 DAR vs. square 1:1 pixels), never forced if the user prefers raw square pixels.
- **4K output:** Support native presentation up to 3840x2160.
- **Consistent frame pacing:** Stable, deterministic frame presentation timing.
- **No generative filters:** No AI/ML upscaling, frame generation, or generative
  texture synthesis.
- **No mandatory extra graphic effects:** No forced CRT masks, scanlines, bloom,
  or blur effects. (Any optional cosmetic filters are out of initial scope and
  would require a separate future ADR.)

### Testing & Scope Constraints

- All future graphics and presentation tests **must** use original or properly
  licensed content (never sprites, tiles, palettes, or screenshots extracted from
  the original game).
- **No renderer is implemented in `v0.1.0-A`.** Implementation is deferred until
  its milestone (`v0.1.0-C`) is explicitly approved.

## Consequences

- Keeps the initial presentation pipeline minimal, deterministic, portable, and
  easy to verify with synthetic/original test patterns.
- Avoids bundling complex shader pipelines or heavy third-party filter libraries
  early in the project.
