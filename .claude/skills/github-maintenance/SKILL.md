---
name: github-maintenance
description: >-
  Maintain public repository presentation, governance files, issue/PR templates,
  changelog entries, and GitHub Actions workflows. Activate when editing
  README.md, CONTRIBUTING.md, SECURITY.md, CHANGELOG.md, .editorconfig, or
  files under .github/.
---

<!-- GENERATED ADAPTER: edit .agents/skills/github-maintenance/SKILL.md and run `python tools/sync_agent_skills.py` -->

# GitHub Maintenance

Follow repository safety, scope, and tone rules in
[AGENTS.md](../../../AGENTS.md).

## Activation

- **Use when:** authoring or updating `README.md`, `CONTRIBUTING.md`,
  `SECURITY.md`, `CHANGELOG.md`, `.editorconfig`, `.github/ISSUE_TEMPLATE/*`,
  `.github/PULL_REQUEST_TEMPLATE.md`, or `.github/workflows/*`.
- **Skip when:** changing internal Python/C++ logic that does not affect public
  docs, contribution rules, release notes, or CI workflows.

## Procedure

1. **Keep public docs in English and factual:**
   - State current milestone status accurately and separate **confirmed**
     capabilities/platforms from **planned** ones.
   - Use minimalist, technical, non-promotional prose without excess emojis.
   - Never invent features, benchmarks, screenshots, or performance claims.
2. **Enforce IP and licensing clarity:**
   - Clearly state that no ROMs or proprietary game assets are included and that
     the project is independent and unaffiliated with Nintendo, APE Inc., or HAL
     Laboratory.
   - Keep issue and PR templates explicit about prohibiting ROMs, patches, saves,
     and game screenshots in attachments.
   - Ensure `README.md` and `CONTRIBUTING.md` state that the repository license
     applies only to original repository works and link to
     [THIRD_PARTY_NOTICES.md](../../../THIRD_PARTY_NOTICES.md).
3. **Keep badges strictly truthful:**
   - Add a CI badge only when a matching workflow file exists in
     `.github/workflows/` on the target repository and branch.
   - Never add static or fabricated status badges.
4. **Maintain lean, reproducible GitHub Actions workflows:**
   - Set explicit least-privilege `permissions` (e.g., `contents: read`).
   - Run the same verification commands documented in `docs/testing/README.md`
     so local checks match CI.
   - Prioritize Windows and Linux runners; include macOS when viable.
   - Keep workflows compatible with Python 3.10+ stdlib and zero paid services.
5. **Update changelog conservatively:**
   - Record only completed, verified changes under `CHANGELOG.md` using clear
     categories (`Added`, `Changed`, `Fixed`, `Security`), keeping unreleased
     branch work separated from tagged releases.

## Constraints

- Never push changes, open/merge PRs, or edit remote repository settings without
  explicit user authorization.
- Keep `.github/workflows/*.yml`, templates, and dotfiles normalized to LF.
- Do not duplicate `AGENTS.md` rules verbatim into public contributor docs; link
  or summarize contributor-facing requirements cleanly.

## Acceptance Criteria

- All internal Markdown links in public docs and templates resolve cleanly.
- Every README badge points to an existing workflow file under
  `.github/workflows/`.
- No unimplemented feature, proprietary asset, or invented metric appears in
  public documentation.
