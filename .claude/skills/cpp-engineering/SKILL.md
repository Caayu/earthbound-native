---
name: cpp-engineering
description: >-
  Enforce ISO C++20 style, strict warnings, RAII ownership, fixed-width types,
  acyclic module boundaries, and sanitizer hygiene when editing C++ sources
  under src/ or tests/cpp/.
---

<!-- GENERATED ADAPTER: edit .agents/skills/cpp-engineering/SKILL.md and run `python tools/sync_agent_skills.py` -->

# C++ Engineering

Follow repository rules in [AGENTS.md](../../../AGENTS.md) and the language
baseline in [ADR-0003](../../../docs/decisions/ADR-0003-technical-foundation-and-cpp-architecture.md).

## Activation

- **Use when:** adding or modifying `.hpp`, `.h`, or `.cpp` files under
  `src/` or `tests/cpp/`, or tuning warning flags in
  [CompilerWarnings.cmake](../../../cmake/CompilerWarnings.cmake).
- **Skip when:** editing only Python scripts, Markdown docs, or JSON manifests.

## Procedure

1. **Preserve acyclic dependencies:**
   - `src/core/` — C++20 standard library only (zero OS or SDL headers).
   - `src/presentation/` — depends on `core` only (headless-testable).
   - `src/platform/` — depends on `core`, `presentation`, and `PRIVATE SDL3::SDL3`.
   - `src/app/` — wires modules together; never includes `<SDL3/...>` directly.
2. **Use explicit RAII ownership:** Manage OS/SDL handles with
   `std::unique_ptr` custom deleters or dedicated non-copyable scope guards.
   Avoid raw owning pointers, `new`/`delete`, and global mutable state.
3. **Use fixed-width types at boundaries:** Prefer `<cstdint>` (`int32_t`,
   `uint32_t`, `int64_t`) for pixel formats, geometry, and nanosecond timing;
   use `std::span` for non-owning buffer views.
4. **Stay minimal and warning-free:** Avoid speculative abstractions, generic
   engine layers, or unused extension points. Write clean ISO C++20 that passes
   `EBN_WARNINGS_AS_ERRORS=ON` (`/W4 /permissive- /utf-8 /EHsc /WX` on MSVC;
   `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror` on
   GCC/Clang).
5. **Keep tests deterministic:** Author `Catch2 v3` tests under `tests/cpp/`
   with synthetic in-memory data only; never read ROMs or external files.

## Constraints

- Never copy code from `candidates/` or introduce unapproved dependencies.
- Keep `CMAKE_CXX_EXTENSIONS OFF`; avoid compiler-specific pragmas outside
  isolated `src/core/` or `src/platform/` headers.
- Keep all C++ files UTF-8 without BOM and LF line endings.

## Acceptance Criteria

- Both Debug and Release builds compile with zero warnings under
  `EBN_WARNINGS_AS_ERRORS=ON`.
- No `<SDL3/...>`, `<windows.h>`, or `<unistd.h>` header appears in `src/core/`,
  `src/presentation/`, or public `src/platform/` headers.
- `ctest` passes every `Catch2 v3` target after the latest edit.
