#!/usr/bin/env python3
"""
EarthBound Native — Agent Skills Validator

Validates workspace Agent Skills under `.agents/skills/<name>/SKILL.md`:
- Clean directory layout (no stray files inside `.agents/skills/`).
- Valid UTF-8, LF line endings, no NUL bytes, and concise line budget.
- YAML frontmatter containing `name` (lowercase hyphenated, matching directory,
  unique) and `description` (bounded length for progressive disclosure).
- Required structural sections (`Activation`, `Procedure`, `Constraints`,
  `Acceptance Criteria`).
- Synchronization with `GEMINI.md` fallback index.

Uses only the Python standard library (Python 3.10+).
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

EXIT_OK = 0
EXIT_INVALID = 1
EXIT_ERROR = 2

DEFAULT_MAX_LINES = 200
MIN_DESCRIPTION_CHARS = 20
MAX_DESCRIPTION_CHARS = 500
SKILLS_REL_DIR = Path(".agents") / "skills"
NAME_RE = re.compile(r"^[a-z0-9]+(?:-[a-z0-9]+)*$")
REQUIRED_SECTIONS: tuple[str, ...] = (
    "## Activation",
    "## Procedure",
    "## Constraints",
    "## Acceptance Criteria",
)


def parse_frontmatter(text: str) -> tuple[dict[str, str] | None, str]:
    """Parse minimal YAML frontmatter (single-line and folded/literal block scalars)."""
    lines = text.splitlines()
    if not lines or lines[0].strip() != "---":
        return None, text

    end_idx: int | None = None
    for idx in range(1, len(lines)):
        if lines[idx].strip() == "---":
            end_idx = idx
            break
    if end_idx is None:
        return None, text

    fm_lines = lines[1:end_idx]
    body = "\n".join(lines[end_idx + 1 :])
    data: dict[str, str] = {}
    i = 0
    while i < len(fm_lines):
        raw = fm_lines[i]
        stripped = raw.strip()
        if not stripped or stripped.startswith("#"):
            i += 1
            continue
        match = re.match(r"^([A-Za-z0-9_-]+):\s*(.*)$", raw)
        if not match:
            raise ValueError(f"Unsupported frontmatter line {i + 2}: {raw!r}")
        key = match.group(1)
        val = match.group(2).strip()
        if val in (">", ">-", "|", "|-"):
            block_lines: list[str] = []
            i += 1
            while i < len(fm_lines) and (fm_lines[i].startswith((" ", "\t")) or not fm_lines[i].strip()):
                block_lines.append(fm_lines[i].strip())
                i += 1
            if val.startswith(">"):
                data[key] = " ".join(part for part in block_lines if part).strip()
            else:
                data[key] = "\n".join(block_lines).strip()
            continue
        if len(val) >= 2 and val[0] == val[-1] and val[0] in ("'", '"'):
            val = val[1:-1]
        data[key] = val
        i += 1

    return data, body


def _issue(path: str, rule: str, detail: str) -> dict[str, str]:
    return {"path": path, "rule": rule, "detail": detail}


def check_skills(
    repo_root: Path,
    *,
    max_lines: int = DEFAULT_MAX_LINES,
    check_gemini_index: bool = True,
) -> dict[str, object]:
    root = repo_root.resolve()
    skills_dir = root / SKILLS_REL_DIR
    issues: list[dict[str, str]] = []
    skills_found: list[dict[str, object]] = []
    seen_names: set[str] = set()

    if not skills_dir.is_dir():
        issues.append(
            _issue(
                SKILLS_REL_DIR.as_posix(),
                "missing_skills_dir",
                "workspace skills directory does not exist",
            )
        )
        return {
            "schema_version": 1,
            "ok": False,
            "skill_count": 0,
            "skills": [],
            "issue_count": len(issues),
            "issues": issues,
            "error": None,
        }

    for entry in sorted(skills_dir.iterdir(), key=lambda p: p.name):
        rel_entry = entry.relative_to(root).as_posix()
        if not entry.is_dir():
            issues.append(
                _issue(
                    rel_entry,
                    "stray_entry",
                    "only skill subdirectories (<name>/SKILL.md) belong under .agents/skills/",
                )
            )
            continue

        skill_md = entry / "SKILL.md"
        rel_md = skill_md.relative_to(root).as_posix()
        if not skill_md.is_file():
            issues.append(_issue(rel_entry, "missing_skill_md", "missing required SKILL.md"))
            continue

        raw = skill_md.read_bytes()
        if b"\x00" in raw:
            issues.append(_issue(rel_md, "binary_content", "SKILL.md contains NUL bytes"))
            continue
        if b"\r" in raw:
            issues.append(_issue(rel_md, "crlf_line_endings", "SKILL.md must use LF line endings"))
        try:
            text = raw.decode("utf-8")
        except UnicodeDecodeError as exc:
            issues.append(_issue(rel_md, "invalid_utf8", f"SKILL.md is not valid UTF-8: {exc}"))
            continue

        line_count = len(text.splitlines())
        if line_count > max_lines:
            issues.append(
                _issue(
                    rel_md,
                    "skill_too_long",
                    f"{line_count} lines exceeds progressive-disclosure limit of {max_lines}",
                )
            )

        try:
            frontmatter, body = parse_frontmatter(text)
        except ValueError as exc:
            issues.append(_issue(rel_md, "invalid_frontmatter", str(exc)))
            continue

        if frontmatter is None:
            issues.append(
                _issue(rel_md, "missing_frontmatter", "SKILL.md must start with YAML frontmatter")
            )
            continue

        name = frontmatter.get("name", "").strip()
        desc = frontmatter.get("description", "").strip()

        if not name:
            issues.append(_issue(rel_md, "missing_name", "frontmatter 'name' is required"))
        else:
            if not NAME_RE.match(name):
                issues.append(
                    _issue(
                        rel_md,
                        "invalid_name",
                        f"name {name!r} must be lowercase alphanumeric and hyphenated",
                    )
                )
            if name != entry.name:
                issues.append(
                    _issue(
                        rel_md,
                        "name_dir_mismatch",
                        f"frontmatter name {name!r} does not match directory {entry.name!r}",
                    )
                )
            if name in seen_names:
                issues.append(_issue(rel_md, "duplicate_name", f"duplicate skill name {name!r}"))
            seen_names.add(name)

        if not desc:
            issues.append(
                _issue(rel_md, "missing_description", "frontmatter 'description' is required")
            )
        elif len(desc) < MIN_DESCRIPTION_CHARS:
            issues.append(
                _issue(
                    rel_md,
                    "description_too_short",
                    f"description length {len(desc)} < {MIN_DESCRIPTION_CHARS} chars",
                )
            )
        elif len(desc) > MAX_DESCRIPTION_CHARS:
            issues.append(
                _issue(
                    rel_md,
                    "description_too_long",
                    f"description length {len(desc)} > {MAX_DESCRIPTION_CHARS} chars",
                )
            )

        headings = {line.strip() for line in body.splitlines() if line.startswith("## ")}
        for section in REQUIRED_SECTIONS:
            if section not in headings:
                issues.append(
                    _issue(
                        rel_md,
                        "missing_section",
                        f"missing required section {section!r}",
                    )
                )

        skills_found.append(
            {
                "name": name or entry.name,
                "path": rel_md,
                "lines": line_count,
                "description_chars": len(desc),
            }
        )

    if not skills_found and not issues:
        issues.append(
            _issue(
                SKILLS_REL_DIR.as_posix(),
                "no_skills_found",
                "no skills discovered under .agents/skills/",
            )
        )

    if check_gemini_index:
        gemini_md = root / "GEMINI.md"
        if not gemini_md.is_file():
            issues.append(_issue("GEMINI.md", "missing_gemini_md", "GEMINI.md not found"))
        else:
            gtext = gemini_md.read_text(encoding="utf-8", errors="replace")
            for item in skills_found:
                sname = str(item["name"])
                expected_ref = f".agents/skills/{sname}/SKILL.md"
                if expected_ref not in gtext:
                    issues.append(
                        _issue(
                            "GEMINI.md",
                            "unindexed_skill",
                            f"skill {sname!r} is missing from GEMINI.md ({expected_ref})",
                        )
                    )

    return {
        "schema_version": 1,
        "ok": len(issues) == 0,
        "skill_count": len(skills_found),
        "skills": skills_found,
        "issue_count": len(issues),
        "issues": issues,
        "error": None,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Validate workspace Agent Skills under .agents/skills/.")
    parser.add_argument(
        "--repo-root",
        type=Path,
        default=Path.cwd(),
        help="Repository root directory (default: current directory).",
    )
    parser.add_argument(
        "--max-lines",
        type=int,
        default=DEFAULT_MAX_LINES,
        help=f"Maximum allowed lines per SKILL.md (default: {DEFAULT_MAX_LINES}).",
    )
    parser.add_argument(
        "--no-gemini-check",
        action="store_true",
        help="Skip verifying that GEMINI.md indexes every discovered skill.",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        help="Emit machine-readable JSON output.",
    )
    args = parser.parse_args(argv)

    if args.max_lines <= 0:
        parser.error("--max-lines must be a positive integer.")

    try:
        report = check_skills(
            args.repo_root,
            max_lines=args.max_lines,
            check_gemini_index=not args.no_gemini_check,
        )
    except (OSError, RuntimeError, ValueError) as exc:
        err_report = {
            "schema_version": 1,
            "ok": False,
            "skill_count": 0,
            "skills": [],
            "issue_count": 0,
            "issues": [],
            "error": str(exc),
        }
        if args.json:
            print(json.dumps(err_report, indent=2))
        else:
            print(f"[skills] ERROR: {exc}", file=sys.stderr)
        return EXIT_ERROR

    if args.json:
        print(json.dumps(report, indent=2))
    elif report["ok"]:
        names = ", ".join(str(s["name"]) for s in report["skills"])  # type: ignore[union-attr]
        print(f"[skills] OK: {report['skill_count']} skill(s) validated ({names}).")
    else:
        print(f"[skills] FAILED: {report['issue_count']} issue(s) found:", file=sys.stderr)
        for item in report["issues"]:  # type: ignore[union-attr]
            print(f"  - [{item['rule']}] {item['path']}: {item['detail']}", file=sys.stderr)

    return EXIT_OK if report["ok"] else EXIT_INVALID


if __name__ == "__main__":
    raise SystemExit(main())
