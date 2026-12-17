#!/usr/bin/env python3
"""
EarthBound Native — Internal Markdown Link & Anchor Validator

Inspects tracked Markdown files (or explicit paths) and verifies that all
relative file/directory links and GitHub-style heading anchors resolve inside
the repository, and that no machine-local `file://` URIs are committed.

Uses only the Python standard library (Python 3.10+).
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path
from typing import Iterable
from urllib.parse import unquote

EXIT_OK = 0
EXIT_BROKEN = 1
EXIT_ERROR = 2

_FENCE_RE = re.compile(r"^\s{0,3}(`{3,}|~{3,})")
_HEADING_RE = re.compile(r"^\s{0,3}(#{1,6})[ \t]+(.+?)(?:[ \t]+#+[ \t]*)?$")
_REF_DEF_RE = re.compile(r"^\s{0,3}\[([^\]]+)\]:[ \t]*(?:<([^>]+)>|(\S+))")
_INLINE_LINK_RE = re.compile(r"!?\[(?:[^\[\]]|\[[^\]]*\])*\]\(([^)]+)\)")
_HTML_TAG_RE = re.compile(r"<[^>]+>")
_MD_LINK_IN_TEXT_RE = re.compile(r"!?\[([^\]]*)\]\([^)]*\)")
_EMPH_RE = re.compile(r"(\*\*|__|\*|~~)")
_EXTERNAL_SCHEMES = ("http://", "https://", "mailto:", "tel:")


def _resolve_repo_root(start: Path) -> Path:
    proc = subprocess.run(
        ["git", "rev-parse", "--show-toplevel"],
        cwd=str(start),
        capture_output=True,
        check=False,
    )
    if proc.returncode != 0:
        err = proc.stderr.decode("utf-8", errors="replace").strip()
        raise RuntimeError(f"Not a Git repository: {err or start}")
    return Path(proc.stdout.decode("utf-8", errors="replace").strip())


def _list_tracked_markdown(repo_root: Path) -> list[Path]:
    proc = subprocess.run(
        ["git", "-c", "core.quotepath=false", "ls-files", "-z", "--", "*.md", "*.markdown"],
        cwd=str(repo_root),
        capture_output=True,
        check=False,
    )
    if proc.returncode != 0:
        err = proc.stderr.decode("utf-8", errors="replace").strip()
        raise RuntimeError(f"Failed to list tracked Markdown files: {err}")
    files: list[Path] = []
    for raw in proc.stdout.split(b"\x00"):
        if not raw:
            continue
        rel = raw.decode("utf-8", errors="surrogateescape")
        files.append(repo_root / rel)
    return sorted(files)


def _strip_inline_code(line: str) -> str:
    """Replace backtick-delimited inline code spans with spaces to ignore sample syntax."""
    out: list[str] = []
    i = 0
    n = len(line)
    while i < n:
        if line[i] == "`":
            j = i
            while j < n and line[j] == "`":
                j += 1
            ticks = line[i:j]
            end = line.find(ticks, j)
            if end != -1:
                out.append(" " * (end + len(ticks) - i))
                i = end + len(ticks)
                continue
        out.append(line[i])
        i += 1
    return "".join(out)


def _iter_non_fenced_lines(text: str) -> Iterable[tuple[int, str]]:
    """Yield (1-based line_number, line) outside fenced code blocks."""
    in_fence = False
    fence_char = ""
    fence_len = 0
    for lineno, line in enumerate(text.splitlines(), 1):
        match = _FENCE_RE.match(line)
        if match:
            marker = match.group(1)
            if not in_fence:
                in_fence = True
                fence_char = marker[0]
                fence_len = len(marker)
                continue
            if marker[0] == fence_char and len(marker) >= fence_len and line[match.end() :].strip() == "":
                in_fence = False
                continue
        if not in_fence:
            yield lineno, line


def github_slug(heading: str) -> str:
    """Compute a GitHub-style heading anchor slug."""
    cleaned = _MD_LINK_IN_TEXT_RE.sub(r"\1", heading)
    cleaned = _HTML_TAG_RE.sub("", cleaned)
    cleaned = cleaned.replace("`", "")
    cleaned = _EMPH_RE.sub("", cleaned)
    cleaned = cleaned.strip().lower()
    chars: list[str] = []
    for ch in cleaned:
        if ch.isalnum() or ch in ("-", "_"):
            chars.append(ch)
        elif ch == " ":
            chars.append("-")
    return "".join(chars)


def extract_anchors(text: str) -> set[str]:
    """Return all deduplicated GitHub-style heading anchors in a Markdown document."""
    anchors: set[str] = set()
    counts: dict[str, int] = {}
    for _, line in _iter_non_fenced_lines(text):
        match = _HEADING_RE.match(line)
        if not match:
            continue
        base = github_slug(match.group(2))
        if not base:
            continue
        seen = counts.get(base, 0)
        slug = base if seen == 0 else f"{base}-{seen}"
        counts[base] = seen + 1
        anchors.add(slug)
    return anchors


def _parse_link_destination(raw: str) -> str:
    dest = raw.strip()
    if dest.startswith("<") and ">" in dest:
        return dest[1 : dest.index(">")].strip()
    # Split off optional Markdown link title separated by whitespace.
    for sep in (' "', " '", " ("):
        idx = dest.find(sep)
        if idx != -1:
            dest = dest[:idx]
            break
    return dest.strip()


def extract_links(text: str) -> list[tuple[int, str]]:
    """Return list of (1-based line_number, destination) outside fenced/inline code."""
    links: list[tuple[int, str]] = []
    for lineno, line in _iter_non_fenced_lines(text):
        ref_match = _REF_DEF_RE.match(line)
        if ref_match:
            dest = (ref_match.group(2) or ref_match.group(3) or "").strip()
            if dest:
                links.append((lineno, dest))
            continue
        sanitized = _strip_inline_code(line)
        for match in _INLINE_LINK_RE.finditer(sanitized):
            dest = _parse_link_destination(match.group(1))
            if dest:
                links.append((lineno, dest))
    return links


def _issue(source: str, line: int, target: str, rule: str, detail: str) -> dict[str, object]:
    return {
        "source": source,
        "line": line,
        "target": target,
        "rule": rule,
        "detail": detail,
    }


def check_markdown_files(
    files: Iterable[Path],
    *,
    repo_root: Path,
) -> dict[str, object]:
    root = repo_root.resolve()
    anchor_cache: dict[Path, set[str]] = {}
    issues: list[dict[str, object]] = []
    checked_files = 0
    checked_links = 0

    def get_anchors(md_path: Path) -> set[str]:
        cached = anchor_cache.get(md_path)
        if cached is not None:
            return cached
        content = md_path.read_text(encoding="utf-8", errors="replace")
        parsed = extract_anchors(content)
        anchor_cache[md_path] = parsed
        return parsed

    for md_file in files:
        checked_files += 1
        resolved_src = md_file.resolve()
        try:
            rel_src = resolved_src.relative_to(root).as_posix()
        except ValueError:
            rel_src = md_file.as_posix()

        if not resolved_src.is_file():
            issues.append(_issue(rel_src, 0, rel_src, "missing_source", "file does not exist"))
            continue

        text = resolved_src.read_text(encoding="utf-8", errors="replace")
        anchor_cache.setdefault(resolved_src, extract_anchors(text))

        for lineno, dest in extract_links(text):
            lower = dest.lower()
            if lower.startswith(_EXTERNAL_SCHEMES):
                continue
            checked_links += 1
            if lower.startswith("file:"):
                issues.append(
                    _issue(
                        rel_src,
                        lineno,
                        dest,
                        "local_file_uri",
                        "use repository-relative links instead of machine-local file:// URIs",
                    )
                )
                continue
            if re.match(r"^[a-zA-Z][a-zA-Z0-9+.-]*:", dest):
                # Ignore other non-file URI schemes (e.g., irc:, ssh:) without failing.
                continue

            path_part, has_hash, fragment = dest.partition("#")
            path_part = path_part.partition("?")[0]
            fragment = unquote(fragment).strip().lower() if has_hash else ""

            if not path_part:
                target_path = resolved_src
            else:
                decoded = unquote(path_part)
                if decoded.startswith("/"):
                    target_path = (root / decoded.lstrip("/")).resolve()
                else:
                    target_path = (resolved_src.parent / decoded).resolve()
                try:
                    target_path.relative_to(root)
                except ValueError:
                    issues.append(
                        _issue(
                            rel_src,
                            lineno,
                            dest,
                            "outside_repo",
                            "relative link resolves outside the repository root",
                        )
                    )
                    continue
                if not target_path.exists():
                    issues.append(
                        _issue(
                            rel_src,
                            lineno,
                            dest,
                            "missing_target",
                            f"target does not exist: {path_part}",
                        )
                    )
                    continue

            if has_hash and fragment and target_path.is_file() and target_path.suffix.lower() in {".md", ".markdown"}:
                anchors = get_anchors(target_path)
                if fragment not in anchors:
                    issues.append(
                        _issue(
                            rel_src,
                            lineno,
                            dest,
                            "missing_anchor",
                            f"heading anchor '#{fragment}' not found in {target_path.name}",
                        )
                    )

    return {
        "schema_version": 1,
        "ok": len(issues) == 0,
        "checked_files": checked_files,
        "checked_links": checked_links,
        "issue_count": len(issues),
        "issues": issues,
        "error": None,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Validate internal relative links and heading anchors in Markdown files."
    )
    parser.add_argument(
        "--repo-root",
        type=Path,
        default=Path.cwd(),
        help="Repository root directory (default: current directory).",
    )
    parser.add_argument(
        "--files",
        nargs="+",
        type=Path,
        default=None,
        help="Explicit Markdown files to validate (default: all tracked *.md files).",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        help="Emit machine-readable JSON output.",
    )
    args = parser.parse_args(argv)

    try:
        if args.files is not None:
            root = args.repo_root.resolve()
            files = [p if p.is_absolute() else (root / p) for p in args.files]
        else:
            root = _resolve_repo_root(args.repo_root)
            files = _list_tracked_markdown(root)
        report = check_markdown_files(files, repo_root=root)
    except (OSError, RuntimeError, ValueError) as exc:
        err_report = {
            "schema_version": 1,
            "ok": False,
            "checked_files": 0,
            "checked_links": 0,
            "issue_count": 0,
            "issues": [],
            "error": str(exc),
        }
        if args.json:
            print(json.dumps(err_report, indent=2))
        else:
            print(f"[docs-links] ERROR: {exc}", file=sys.stderr)
        return EXIT_ERROR

    if args.json:
        print(json.dumps(report, indent=2))
    elif report["ok"]:
        print(
            f"[docs-links] OK: {report['checked_links']} internal link(s) across "
            f"{report['checked_files']} file(s) passed."
        )
    else:
        print(f"[docs-links] FAILED: {report['issue_count']} issue(s) found:", file=sys.stderr)
        for item in report["issues"]:  # type: ignore[union-attr]
            print(
                f"  - [{item['rule']}] {item['source']}:{item['line']} -> "
                f"{item['target']} ({item['detail']})",
                file=sys.stderr,
            )

    return EXIT_OK if report["ok"] else EXIT_BROKEN


if __name__ == "__main__":
    raise SystemExit(main())
