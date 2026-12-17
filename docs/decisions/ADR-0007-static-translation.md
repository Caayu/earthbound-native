# ADR-0007: Static translation of synthetic 65C816 programs

- **Status:** Accepted
- **Date:** 2026-12-17
- **Milestone:** v0.2.0

## Context

The research goal is to compile a small, verifiable program into the existing
C++20 host. The experiment needs arithmetic, control flow and memory effects
that can be checked independently of SDL.

## Decision

Use the existing Python 3.10+ standard library at build time to decode original
hexadecimal text fixtures. CMake compiles the emitted C++ in the build tree.
Emit direct operations and conditional jumps to validated instruction boundaries.
Keep CPU state and RAM in the portable core. The application calls the generated
function with an instruction budget and passes the result to presentation.

Use a fixed native-mode profile with 8-bit accumulator and indices, binary
arithmetic and bank zero. Keep code separate from 64 KiB of data. Use the
[WDC W65C816S data sheet](https://www.westerndesigncenter.com/wdc/documentation/w65c816s.pdf)
as the instruction reference. Compare native output with hand-derived states.

## Consequences

Changing the program requires a rebuild. A linear code region ending in STP
allows validation before compilation. Dynamic widths, self-modifying code,
devices, interrupts, timing, full CPU emulation and game loading are out of scope.
No new library or runtime compiler is required.
