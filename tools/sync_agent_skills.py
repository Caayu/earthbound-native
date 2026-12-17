#!/usr/bin/env python3
"""
EarthBound Native — Deterministic Multi-Agent Skill Adapter Sync

Keeps canonical Agent Skills in `.agents/skills/<name>/SKILL.md` (single source
of truth) synchronized with Claude Code's project discovery directory
`.claude/skills/<name>/SKILL.md` using plain UTF-8 LF files (no symlinks,
compatible with Windows and ADR-0001 repository guards).

Usage:
    python tools/sync_agent_skills.py --repo-root .
    python tools/sync_agent_skills.py --repo-root . --check [--json]

Uses only the Python 3.10+ standard library.
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import sys
from pathlib import Path

EXIT_OK = 0
EXIT_DRIFT = 1
EXIT_ERROR = 2

CANONICAL_REL_DIR = Path(".agents") / "skills"
ADAPTER_REL_DIRS: tuple[Path, ...] = (Path(".claude") / "skills",)


def _find_frontmatter_end(lines: list[str]) -> int | None:
    if not lines or lines[0].strip() != "---":
        return None
    for idx in range(1, len(lines)):
        if lines[idx].strip() == "---":
            return idx
    return None


def render_adapter_content(skill_name: str, canonical_bytes: bytes) -> bytes:
    """Render deterministic LF adapter bytes with an explicit generated header."""
    text = canonical_bytes.decode("utf-8").replace("\r\n", "\n").replace("\r", "\n")
    marker = (
        f"<!-- GENERATED ADAPTER: edit .agents/skills/{skill_name}/SKILL.md "
        "and run `python tools/sync_agent_skills.py` -->"
    )
    lines = text.split("\n")
    end_idx = _find_frontmatter_end(lines)
    if end_idx is not None:
        out_lines = lines[: end_idx + 1] + ["", marker] + lines[end_idx + 1 :]
    else:
        out_lines = [marker, ""] + lines
    rendered = "\n".join(out_lines)
    if not rendered.endswith("\n"):
        rendered += "\n"
    return rendered.encode("utf-8")


def _issue(path: str, rule: str, detail: str) -> dict[str, str]:
    return {"path": path, "rule": rule, "detail": detail}


def _has_symlink(path: Path) -> bool:
    if os.path.islink(path):
        return True
    if path.is_dir():
        for root_str, dirs, files in os.walk(path, followlinks=False):
            root_path = Path(root_str)
            for name in dirs + files:
                if os.path.islink(root_path / name):
                    return True
    return False


def sync_or_check(repo_root: Path, *, check_only: bool) -> dict[str, object]:
    root = repo_root.resolve()
    canonical_dir = root / CANONICAL_REL_DIR
    issues: list[dict[str, str]] = []
    updated: list[str] = []
    removed: list[str] = []
    canonical_skills: dict[str, bytes] = {}

    if os.path.islink(canonical_dir):
        issues.append(
            _issue(CANONICAL_REL_DIR.as_posix(), "symlink_forbidden", "canonical skills dir is a symlink")
        )
    elif not canonical_dir.is_dir():
        issues.append(
            _issue(CANONICAL_REL_DIR.as_posix(), "missing_canonical_dir", "canonical skills dir not found")
        )
    else:
        for entry in sorted(canonical_dir.iterdir(), key=lambda p: p.name):
            if os.path.islink(entry):
                issues.append(
                    _issue(entry.relative_to(root).as_posix(), "symlink_forbidden", "symlinks are forbidden")
                )
                continue
            skill_md = entry / "SKILL.md"
            if not entry.is_dir() or not skill_md.is_file() or os.path.islink(skill_md):
                continue
            try:
                canonical_skills[entry.name] = render_adapter_content(entry.name, skill_md.read_bytes())
            except UnicodeDecodeError as exc:
                issues.append(
                    _issue(skill_md.relative_to(root).as_posix(), "invalid_utf8", str(exc))
                )

    for rel_adapter in ADAPTER_REL_DIRS:
        adapter_dir = root / rel_adapter
        if os.path.islink(adapter_dir):
            issues.append(
                _issue(rel_adapter.as_posix(), "symlink_forbidden", "adapter skills dir is a symlink")
            )
            continue

        if not adapter_dir.exists():
            if check_only:
                if canonical_skills:
                    issues.append(
                        _issue(
                            rel_adapter.as_posix(),
                            "missing_adapter_dir",
                            "adapter directory missing; run python tools/sync_agent_skills.py",
                        )
                    )
                continue
            adapter_dir.mkdir(parents=True, exist_ok=True)
        elif not adapter_dir.is_dir():
            issues.append(
                _issue(rel_adapter.as_posix(), "invalid_adapter_dir", "expected directory for adapter skills")
            )
            continue

        expected_names = set(canonical_skills.keys())
        for existing in sorted(adapter_dir.iterdir(), key=lambda p: p.name):
            rel_existing = existing.relative_to(root).as_posix()
            if _has_symlink(existing):
                issues.append(
                    _issue(rel_existing, "symlink_forbidden", "symlinks are forbidden inside adapter dirs")
                )
                continue
            if not existing.is_dir() or existing.name not in expected_names:
                if check_only:
                    issues.append(
                        _issue(rel_existing, "stale_adapter_entry", "unexpected entry not in .agents/skills/")
                    )
                else:
                    if existing.is_dir():
                        shutil.rmtree(existing)
                    else:
                        existing.unlink()
                    removed.append(rel_existing)
                continue

            for child in sorted(existing.iterdir(), key=lambda p: p.name):
                if child.name != "SKILL.md":
                    rel_child = child.relative_to(root).as_posix()
                    if check_only:
                        issues.append(
                            _issue(rel_child, "unexpected_adapter_file", "extra file inside adapter skill dir")
                        )
                    else:
                        if child.is_dir():
                            shutil.rmtree(child)
                        else:
                            child.unlink()
                        removed.append(rel_child)

        for name, expected_bytes in sorted(canonical_skills.items()):
            target_dir = adapter_dir / name
            target_md = target_dir / "SKILL.md"
            rel_md = target_md.relative_to(root).as_posix()
            if os.path.islink(target_dir) or os.path.islink(target_md):
                issues.append(_issue(rel_md, "symlink_forbidden", "symlinks are forbidden"))
                continue
            current = target_md.read_bytes() if target_md.is_file() else None
            if current != expected_bytes:
                if check_only:
                    rule = "missing_adapter_skill" if current is None else "adapter_drift"
                    issues.append(
                        _issue(
                            rel_md,
                            rule,
                            "out of sync with .agents/skills; run python tools/sync_agent_skills.py",
                        )
                    )
                else:
                    target_dir.mkdir(parents=True, exist_ok=True)
                    target_md.write_bytes(expected_bytes)
                    updated.append(rel_md)

    return {
        "schema_version": 1,
        "ok": len(issues) == 0,
        "mode": "check" if check_only else "sync",
        "canonical_count": len(canonical_skills),
        "adapters": [p.as_posix() for p in ADAPTER_REL_DIRS],
        "updated": updated,
        "removed": removed,
        "issue_count": len(issues),
        "issues": issues,
        "error": None,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Sync canonical .agents/skills to agent adapters.")
    parser.add_argument("--repo-root", type=Path, default=Path("."), help="Repository root directory.")
    parser.add_argument("--check", action="store_true", help="Verify sync without modifying files.")
    parser.add_argument("--json", action="store_true", dest="as_json", help="Emit JSON output.")
    args = parser.parse_args(argv)

    try:
        result = sync_or_check(args.repo_root, check_only=args.check)
    except Exception as exc:  # pragma: no cover - fail closed
        payload = {"schema_version": 1, "ok": False, "error": str(exc)}
        if args.as_json:
            print(json.dumps(payload, indent=2))
        else:
            print(f"[sync-skills] ERROR: {exc}", file=sys.stderr)
        return EXIT_ERROR

    if args.as_json:
        print(json.dumps(result, indent=2))
    elif result["ok"]:
        if args.check:
            print(f"[sync-skills] OK: {result['canonical_count']} skill(s) in sync across {len(ADAPTER_REL_DIRS)} adapter(s).")
        else:
            print(
                f"[sync-skills] OK: synced {result['canonical_count']} skill(s) "
                f"(updated={len(result['updated'])}, removed={len(result['removed'])})."
            )
    else:
        for item in result["issues"]:
            print(f"[sync-skills] FAIL ({item['rule']}) {item['path']}: {item['detail']}", file=sys.stderr)

    return EXIT_OK if result["ok"] else EXIT_DRIFT


if __name__ == "__main__":
    sys.exit(main())
