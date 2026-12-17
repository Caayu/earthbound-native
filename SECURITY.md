# Security & IP-Leakage Policy

## Scope

This policy covers two categories of sensitive reports for `earthbound-native`:

1. **Software and repository security vulnerabilities:** e.g., unsafe path
   handling, command injection, or bypasses in `tools/verify_rom.py`,
   `tools/check_staged.py`, `.githooks/pre-commit`, `.gitignore`, or GitHub
   Actions workflows.
2. **Accidental exposure of secrets or proprietary game material:** e.g.,
   credentials, private keys, ROM images, patches, extracted game assets, or
   copyrighted screenshots inadvertently committed to the repository or posted
   in an issue/pull request.

## Supported State

Only the latest state of the `main` branch (and active release branches once
tagged releases begin) receives security fixes.

## Reporting a Vulnerability or Exposure

**Do not open a public GitHub issue** containing exploit details, credentials,
or proprietary game files.

Instead, report privately through one of the following channels:

1. **Preferred:** GitHub Private Vulnerability Reporting on the repository's
   **Security** tab (`https://github.com/Caayu/earthbound-native/security/advisories/new`).
2. **Fallback (if private advisories are unavailable):** Contact the repository
   maintainer (`Caayu`) via GitHub profile or commit author email without
   attaching copyrighted game files or live secrets.

### What to Include

- A concise description of the issue and affected file(s) or commit SHA.
- Minimal reproduction steps using **synthetic** inputs only.
- Potential impact and any suggested remediation.

## Response Expectations

This repository is maintained on a best-effort volunteer basis; there is no
guaranteed response SLA, though reports are reviewed as promptly as possible.
Once confirmed, the maintainer will coordinate remediation (and history cleanup
if a secret or proprietary file entered Git history) before public disclosure.
