# ADR-0008 — SNES runtime

- **Status:** Accepted
- **Date:** 2026-12-17
- **Milestone:** v0.3.0

## Context

The requested local cartridge player needs an interacting CPU, bus, video,
audio and controller system. The synthetic translator in
[ADR-0007](ADR-0007-static-translation.md) only implements a small subset.

## Decision

Approve the [audited LakeSnes subset](../audit/2026-12-17-snes-cores.md)
under MIT as a private C library. Extend ADR-0003 and ADR-0005 with one
pinned source download for this library, which lacks a CMake package.
Verify the archive before selecting files in memory. Omit firmware and
implement the initial SPC port transfer in original host code. Do not
ship a boot image. Stage its [license](../../THIRD_PARTY_NOTICES.md).

Keep the C API inside a dedicated SNES adapter. The app connects that
adapter to the existing Classic framebuffer, SDL3 host and fixed-step clock.
Select a single local file explicitly, read it in memory, bound sizes and
reject unsupported chips. Keep cartridge RAM volatile. Disable capture
and file telemetry in cartridge mode. Keep the original synthetic C++20
translation path available via `--scene native`.

## Consequences

The host runs native machine code and interprets guest instructions.
Compatibility depends on the mapper, timing and audio upload protocol.
Tests use original homebrew created in memory or in temporary directories.
The player does not require a game image at build time.
