# ADR-0004: Repository License (`MIT`)

- **Status:** Accepted
- **Date:** 2026-12-17
- **Milestone:** `v0.1.0-B`

## Context

In `v0.1.0-A`, the repository had no `LICENSE` file
([2026-12-17-initial-audit.md](../audit/2026-12-17-initial-audit.md)). Because
`https://github.com/Caayu/earthbound-native.git` is a public repository, leaving
it unlicensed defaults to "all rights reserved," preventing external users and
contributors from knowing how original code, tooling, and documentation may be
used or redistributed.

On 2026-12-17, the repository owner (`Caayu`) explicitly approved the **MIT
License** for original works authored in `earthbound-native`.

## Decision

1. Add the standard **MIT License** text at [LICENSE](../../LICENSE) with
   copyright line `Copyright (c) 2026 Caayu`.
2. **Strict scope:** `LICENSE` applies **exclusively** to original code, scripts,
   and documentation authored for `earthbound-native`. It does **not** grant
   rights to or relicense:
   - Any external reference clone under `candidates/` (see
     [2026-12-17-candidate-audit.md](../audit/2026-12-17-candidate-audit.md)).
   - Any future third-party library, which retains its own upstream license and
     must be documented in [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md).
   - Any proprietary ROM, patch, save file, screenshot, or asset belonging to
     the rights holders of *EarthBound* or *Mother 2*.
3. **Compatibility rule:** Future dependencies added to the repository must be
   verified for compatibility with `MIT` (preferring `MIT`, `zlib`,
   `BSD-2/3-Clause`, `ISC`, `BSL-1.0`, or `Apache-2.0`). Introducing copyleft
   (e.g., `LGPL-2.1-or-later`, `GPL-3.0`) or non-OSI/noncommercial code (e.g.,
   `PolyForm-Noncommercial-1.0.0`) requires explicit user approval and a new ADR
   documenting compliance obligations or scope changes.

## Consequences

- Provides a simple, unambiguous, OSI-approved permissive license for all
  original tooling, docs, and future clean-room native code.
- Preserves strict legal separation between original repository works,
  third-party components, and proprietary game intellectual property.
- Contributions are accepted under the same MIT terms (documented in
  `CONTRIBUTING.md`).
