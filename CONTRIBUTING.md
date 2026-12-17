# Contributing to EarthBound Native

Thank you for your interest in contributing to `earthbound-native`. Because this
is a clean-room digital-preservation project, all contributions follow strict
intellectual-property, licensing, and verification standards.

## 1. Intellectual Property & Licensing Rules

- **Original work only:** By submitting a pull request, you confirm that your
  contribution is your own original work and may be licensed under the
  repository's [MIT License](LICENSE)
  ([ADR-0004](docs/decisions/ADR-0004-repository-license.md)).
- **No proprietary game material:** Never commit, paste, attach, or link to ROM
  images, patches, save files, save states, debug dumps, extracted audio/tile
  data, or screenshots from *EarthBound*, *Mother 2*, or any other copyrighted
  game.
- **No unapproved third-party code:** Do not copy code from external
  repositories (including any local clones under `candidates/`) or introduce new
  dependencies or Git submodules without:
  1. Verifying the exact SPDX license, provenance, and transitive obligations.
  2. Updating [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
  3. Recording an ADR under [docs/decisions/](docs/decisions/README.md).
- **No unauthorized binary fixtures:** Any future tracked binary fixture must be
  original or verifiably licensed and allowlisted via ADR
  ([ADR-0001](docs/decisions/ADR-0001-repository-security-and-pre-commit.md)).

## 2. Environment Setup

1. Clone the repository and create a focused branch from `main`.
2. Activate the versioned pre-commit hook:
   ```sh
   python tools/install_hooks.py
   python tools/install_hooks.py --check
   ```
3. Never bypass `.githooks/pre-commit` with `--no-verify` and never force-stage
   ignored files with `git add -f`.
4. Follow `.editorconfig` and `.gitattributes` (UTF-8, LF line endings, trailing
   newline).

If you use an AI coding assistant on this repository, it must follow
[AGENTS.md](AGENTS.md).

## 3. Coding, Documentation & Commit Conventions

- **Scope:** Keep pull requests focused on a single task and aligned with the
  active milestone in [docs/ROADMAP.md](docs/ROADMAP.md). Discuss architectural
  or scope changes in an issue or ADR before implementing them.
- **Language:** Write code, comments, public documentation, and commit messages
  in **English**.
- **Commits:** Use small, incremental
  [Conventional Commits](https://www.conventionalcommits.org/) (for example:
  `feat(tools): ...`, `fix(tests): ...`, `docs: ...`, `ci: ...`,
  `chore(security): ...`). Do not include AI `Co-Authored-By:` trailers.
- **Tests:** Automated tests must use synthetic, original, or verifiably
  licensed fixtures created in temporary directories.

## 4. Required Checks Before Opening a Pull Request

Run all checks matching `.github/workflows/ci.yml` after your final edit:

```sh
python tools/install_hooks.py --check
python tools/check_staged.py --tracked --repo-root .
python tools/check_docs_links.py --repo-root .
python tools/check_skills.py --repo-root .
python -m unittest discover -s tests -v
```

Report the exact commands and results in the pull request description. If a
check could not run in your environment, state so explicitly.

## 5. Architecture Decisions & Security

- Record durable technical, security, licensing, or scope decisions as ADRs
  under [docs/decisions/](docs/decisions/README.md). Supersede accepted ADRs
  rather than silently rewriting them.
- Report security vulnerabilities or accidental exposure of proprietary assets
  or secrets using [SECURITY.md](SECURITY.md) — **never** in a public issue.
