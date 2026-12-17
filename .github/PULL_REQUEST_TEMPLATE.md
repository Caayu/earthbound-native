## Summary

- Concise description of what changed and why.
- Active milestone / related issue or ADR (if applicable):

## Verification Executed

List the exact commands run after your final edit and their observed exit codes:

```sh
python tools/install_hooks.py --check
python tools/check_staged.py --tracked --repo-root .
python tools/check_docs_links.py --repo-root .
python tools/check_skills.py --repo-root .
python -m unittest discover -s tests -v
```

- **Results:** (include exit codes, test counts, and any checks that could not be run locally)

## Checklist

- [ ] No ROMs, patches, saves, save states, extracted assets, copyrighted game screenshots, or secrets are included.
- [ ] All new code, scripts, and documentation are original and compatible with the [MIT License](../LICENSE).
- [ ] Any new third-party dependency or allowlisted binary fixture is documented in [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md) and approved via ADR.
- [ ] All new/updated automated tests use synthetic, original, or verifiably licensed fixtures only.
- [ ] Local pre-commit hook ran without `--no-verify`, and `.githooks/*` remain LF with mode `100755`.
- [ ] Public documentation is in English, factual, and free of unverified claims.
- [ ] Commits follow Conventional Commits in English with no AI `Co-Authored-By:` trailers (see [CONTRIBUTING.md](../CONTRIBUTING.md) and [AGENTS.md](../AGENTS.md)).
