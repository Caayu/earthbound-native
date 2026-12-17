# Next Tasks

## v0.2.0 — Native Execution Research

- [x] Decode and emit C++ for synthetic programs. Run
  `python -m unittest discover -s tests -p test_translate.py -v` and expect
  correct widths, signed targets and diagnostics for malformed programs.
- [x] Compile and execute generated programs. Run
  `./tools/build_win64.ps1 -Config Debug -WarningsAsErrors -Test` and repeat
  with Release. Expect all CTest cases to pass including CPU, RAM, flags,
  loop limits and reference comparisons.
- [x] Display the computed series. Run the staged executable with
  `--scene native --max-frames 120`. Expect 7 through 42, a matching
  reference and exit 0. Include the smoke test in all three native CI jobs.
- [x] Stage Windows x64 with `./tools/build_win64.ps1 -Config Release -WarningsAsErrors -Test -Stage -StageDir dist/v0.2.0-win64`.
  Run the staged executable with `--benchmark-native` and expect a verified
  checksum and positive elapsed time. Record results and limitations.
- [x] Run the [standard checks](testing/README.md#standard-commands) for hooks,
  staged and tracked files, links, skills and Python tests. Expect zero exits.
  Refresh the [handoff](HANDOFF.md) and stop at this milestone.

[Local verification](testing/evidence-v0.2.0.md) is complete. Remote CI remains
unexecuted for this branch. No next milestone is authorized.

Previous milestones are summarized in the [roadmap](ROADMAP.md).
