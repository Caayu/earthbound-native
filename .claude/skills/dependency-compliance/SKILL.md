---
name: dependency-compliance
description: >-
  Audit external reference clones, proposed third-party dependencies, licenses,
  provenance, and transitive obligations. Activate before evaluating candidates,
  adding any library or fixture, updating THIRD_PARTY_NOTICES.md, or writing a
  licensing ADR.
---

<!-- GENERATED ADAPTER: edit .agents/skills/dependency-compliance/SKILL.md and run `python tools/sync_agent_skills.py` -->

# Dependency Compliance

Follow the safety and IP rules in [AGENTS.md](../../../AGENTS.md) and the binary
allowlist policy in
[ADR-0001](../../../docs/decisions/ADR-0001-repository-security-and-pre-commit.md).

## Activation

- **Use when:** inspecting `candidates/`, reviewing a candidate framework or
  library, checking SPDX license compatibility, updating
  [THIRD_PARTY_NOTICES.md](../../../THIRD_PARTY_NOTICES.md), or authoring a
  dependency/licensing ADR.
- **Skip when:** editing only original repository code or documentation with no
  external code, license, or asset changes.

## Procedure

1. **Inspect metadata without copying:** Record upstream URL, exact commit SHA
   (or release tag), commit date, and whether the clone is partial/blobless or
   contains uninitialized git submodules (`git ls-files --stage | ... 160000`).
2. **Verify license and provenance texts:**
   - Check root `LICENSE`, `COPYING`, `NOTICE`, `PERMISSIONS`, `PATENTS`, and
     attribution files.
   - Treat repositories with **no license file** as "all rights reserved" even
     if their README says "open-source."
   - Check for conflicting or duplicated attribution clauses, derived upstream
     works (such as unlicensed disassemblies), and vendored third-party folders.
3. **Catalog transitive dependencies and embedded files:**
   - List vendored libraries, submodules, and required runtime/build deps with
     their exact SPDX identifiers (e.g., `MIT`, `zlib`, `ISC`,
     `LGPL-2.1-or-later`, `GPL-3.0-only`, `PolyForm-Noncommercial-1.0.0`).
   - Flag prebuilt binaries, archives, and proprietary game screenshots/assets
     committed upstream.
4. **Assess compatibility and permissions:** Compare obligations against the
   repository license (patent clauses, noncommercial restrictions, copyleft
   relinking, binary notice propagation, toolchain constraints). Record what
   explicit permission or remediation is required before any reuse.
5. **Document the verdict:** Write findings under `docs/audit/`, update
   `THIRD_PARTY_NOTICES.md`, and record an ADR under `docs/decisions/` before
   incorporating any approved dependency or allowlisted binary fixture.

## Constraints

- Never incorporate, copy, vendor, or add as a submodule any code or asset whose
  license or provenance is missing, conflicting, or unapproved.
- Never apply this repository's license to third-party or upstream code.
- Never extract, move, rename, or commit proprietary ROMs, patches, saves, or
  game screenshots.
- Avoid recursive directory dumps of `candidates/`; inspect targeted metadata
  files only.

## Acceptance Criteria

- Audit record lists exact URL, full commit SHA, observed license, transitive
  dependencies, restrictions, uninitialized submodules (if any), required
  permissions, and a clear verdict for every evaluated item.
- `THIRD_PARTY_NOTICES.md` matches actual tracked contents and references the
  audit document.
- Zero unapproved files or gitlinks are added to tracked paths.
