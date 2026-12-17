---
name: release-engineering
description: >-
  Stage reproducible local and release binary bundles with third-party notices,
  SHA-256 checksums, clean CHANGELOG entries, and strict git-ignored output
  paths. Activate when staging binaries or preparing a release.
---

<!-- GENERATED ADAPTER: edit .agents/skills/release-engineering/SKILL.md and run `python tools/sync_agent_skills.py` -->

# Release Engineering

Follow release, notice, and Git safety rules in [AGENTS.md](../../../AGENTS.md)
and [ADR-0005](../../../docs/decisions/ADR-0005-native-dependencies-and-vcpkg-baseline.md).

## Activation

- **Use when:** writing staging/packaging scripts, assembling local Release
  deliverables under `dist/`, generating checksums, updating
  [CHANGELOG.md](../../../CHANGELOG.md), or preparing a tagged release.
- **Skip when:** iterating on internal C++ unit tests or documentation typos.

## Procedure

1. **Stage strictly into git-ignored directories:** Output local Windows x64
   Release bundles to `dist/win64-release/` (ignored by `.gitignore`). Confirm
   `git check-ignore -v dist/win64-release` succeeds and `git status -sb` stays
   clean.
2. **Bundle required binaries and legal notices only:**
   - `earthbound-native.exe` (Release build) and runtime `SDL3.dll` (no `.pdb`,
     no Debug DLLs, no `Catch2` test binaries, no ROMs or saves).
   - Repository [LICENSE](../../../LICENSE) and
     [THIRD_PARTY_NOTICES.md](../../../THIRD_PARTY_NOTICES.md).
   - `licenses/sdl3-copyright.txt` copied from the matching `vcpkg_installed`
     `share/sdl3/copyright` file.
3. **Generate integrity checksums:** Emit `SHA256SUMS.txt` (lowercase hex SHA-256
   and relative POSIX path) for every staged file inside the bundle directory.
4. **Keep changelog and versions truthful:** Record only verified changes in
   [CHANGELOG.md](../../../CHANGELOG.md) under `Added`, `Changed`, `Fixed`, or
   `Security`. Keep unreleased milestone work under `[Unreleased]` until a Git
   tag is explicitly authorized.
5. **Smoke-test the staged bundle:** Run the staged executable directly from its
   output folder (not `build/`) to verify DLL resolution and clean exit.

## Constraints

- Never commit `.exe`, `.dll`, `.pdb`, archives, or screenshots to Git.
- Never push, create Git tags, or publish GitHub Releases without explicit user
  authorization.
- Never include `Catch2` or proprietary game assets in any staged package.

## Acceptance Criteria

- `dist/win64-release/` launches cleanly standalone and is fully git-ignored.
- `LICENSE`, `THIRD_PARTY_NOTICES.md`, `licenses/sdl3-copyright.txt`, and
  `SHA256SUMS.txt` are present and valid.
- `git status -sb` reports zero untracked binaries or staging files.
