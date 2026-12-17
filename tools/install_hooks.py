#!/usr/bin/env python3
"""Configure or verify the repository-local Git hooks path (.githooks)."""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

EXPECTED_HOOKS_PATH = ".githooks"
REQUIRED_HOOKS = ("pre-commit",)


def _run_git(repo_root: Path, args: list[str]) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        ["git", *args],
        cwd=str(repo_root),
        text=True,
        capture_output=True,
        check=False,
    )


def resolve_repo_root(start: Path) -> Path:
    proc = _run_git(start, ["rev-parse", "--show-toplevel"])
    if proc.returncode != 0:
        raise RuntimeError(proc.stderr.strip() or f"Not a Git repository: {start}")
    return Path(proc.stdout.strip())


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Install or verify versioned Git hooks.")
    parser.add_argument(
        "--check",
        action="store_true",
        help="Verify that core.hooksPath points to .githooks without modifying config.",
    )
    parser.add_argument(
        "--repo-root",
        type=Path,
        default=Path.cwd(),
        help="Repository root directory (default: current directory).",
    )
    args = parser.parse_args(argv)

    try:
        repo_root = resolve_repo_root(args.repo_root)
    except (OSError, RuntimeError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2

    missing = [
        name for name in REQUIRED_HOOKS if not (repo_root / EXPECTED_HOOKS_PATH / name).is_file()
    ]
    if missing:
        print(
            f"ERROR: Missing required hook file(s) in {EXPECTED_HOOKS_PATH}/: {', '.join(missing)}",
            file=sys.stderr,
        )
        return 1

    if args.check:
        proc = _run_git(repo_root, ["config", "--get", "core.hooksPath"])
        current = proc.stdout.strip()
        if proc.returncode != 0 or current != EXPECTED_HOOKS_PATH:
            print(
                f"ERROR: core.hooksPath is {current!r}; expected {EXPECTED_HOOKS_PATH!r}. "
                "Run 'python tools/install_hooks.py'.",
                file=sys.stderr,
            )
            return 1
        print(f"OK: core.hooksPath is configured to '{current}'.")
        return 0

    proc = _run_git(repo_root, ["config", "--local", "core.hooksPath", EXPECTED_HOOKS_PATH])
    if proc.returncode != 0:
        print(f"ERROR: Failed to set core.hooksPath: {proc.stderr.strip()}", file=sys.stderr)
        return 1

    print(f"Configured local core.hooksPath = '{EXPECTED_HOOKS_PATH}' for {repo_root}.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
