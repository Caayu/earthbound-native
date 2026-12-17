# Next Tasks

## Completed Milestones

- **`v0.1.0-A`** — `main` `94519a8` ([evidence-v0.1.0-A.md](testing/evidence-v0.1.0-A.md)).
- **`v0.1.0-B`** — `main` `3a64b13` (PR #1, [evidence-v0.1.0-B.md](testing/evidence-v0.1.0-B.md)).
- **`v0.1.0-C`** — `main` `ffd4bd3` (PR #2, 6/6 CI across Windows x64, Linux x64, and macOS arm64; [evidence-v0.1.0-C.md](testing/evidence-v0.1.0-C.md)).
- **`v0.1.0-D`** — Classic rendering validation ([PR #3](https://github.com/Caayu/earthbound-native/pull/3), [evidence](testing/evidence-v0.1.0-D.md)).

## v0.1.0 closeout

- [x] Consolidate the demo. Run the [Release instructions](../README.md#run-the-demo)
  with `--max-frames 120`. Expect version `0.1.0` and exit code 0.
- [x] Record [BUG-015](BUG_REGISTRY.md#bug-015) with both warmup lengths,
  measured frame counts and a reproduction command.

Verify integration with `gh pr checks 3` (six passing jobs),
`gh pr view 3 --json state,mergeCommit` (state `MERGED`) and
`git rev-list --left-right --count main...origin/main` (expected `0 0`
after fetching).

## Next milestone

No active tasks. `v0.2.0` requires separate approval. See the
[roadmap](ROADMAP.md) for future scope.
