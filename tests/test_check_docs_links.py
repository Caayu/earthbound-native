"""Unit tests for tools/check_docs_links.py (synthetic Markdown fixtures only)."""

from __future__ import annotations

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT / "tools"))

import check_docs_links  # noqa: E402


class TestCheckDocsLinks(unittest.TestCase):
    def test_valid_links_anchors_and_code_exclusions(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            docs = root / "docs"
            docs.mkdir()
            (docs / "guide.md").write_text(
                "# Guide — Overview\n\n"
                "## Section `rom_size_kb`\n\n"
                "## Repeat\n\n"
                "## Repeat\n",
                encoding="utf-8",
            )
            index = root / "README.md"
            index.write_text(
                "# Home\n\n"
                "[Guide](docs/guide.md#guide--overview)\n"
                "[Code heading](docs/guide.md#section-rom_size_kb)\n"
                "[First](docs/guide.md#repeat)\n"
                "[Second](docs/guide.md#repeat-1)\n"
                "[Self](#home)\n"
                "[External](https://example.invalid/missing)\n"
                "[Mail](mailto:test@example.invalid)\n"
                "`[Inline code](does-not-exist.md)`\n\n"
                "```markdown\n"
                "[Fenced](also-missing.md)\n"
                "```\n",
                encoding="utf-8",
            )

            report = check_docs_links.check_markdown_files([index, docs / "guide.md"], repo_root=root)
            self.assertTrue(report["ok"], report["issues"])
            self.assertEqual(report["checked_files"], 2)
            self.assertEqual(report["checked_links"], 5)

    def test_detects_broken_links_anchors_escape_and_file_uri(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "target.md").write_text("# Real Heading\n", encoding="utf-8")
            bad = root / "bad.md"
            bad.write_text(
                "[Missing](nope.md)\n"
                "[Bad anchor](target.md#nonexistent)\n"
                "[Escape](../outside.md)\n"
                "[Local](file:///C:/temp/x.md)\n"
                "[ref]: missing-ref.md\n",
                encoding="utf-8",
            )
            report = check_docs_links.check_markdown_files([bad], repo_root=root)
            self.assertFalse(report["ok"])
            rules = {item["rule"] for item in report["issues"]}  # type: ignore[index]
            self.assertEqual(
                rules,
                {"missing_target", "missing_anchor", "outside_repo", "local_file_uri"},
            )
            self.assertEqual(report["issue_count"], 5)

    def test_cli_json_and_error_exit_code(self) -> None:
        script = str(REPO_ROOT / "tools" / "check_docs_links.py")
        with tempfile.TemporaryDirectory() as tmp:
            tmp_dir = Path(tmp)
            doc = tmp_dir / "ok.md"
            doc.write_text("# OK\n", encoding="utf-8")

            r_ok = subprocess.run(
                [sys.executable, script, "--repo-root", str(tmp_dir), "--files", str(doc), "--json"],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(r_ok.returncode, check_docs_links.EXIT_OK, r_ok.stdout + r_ok.stderr)
            self.assertTrue(json.loads(r_ok.stdout)["ok"])

            # Non-git directory without --files fails closed with exit code 2
            r_err = subprocess.run(
                [sys.executable, script, "--repo-root", str(tmp_dir), "--json"],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(r_err.returncode, check_docs_links.EXIT_ERROR)
            self.assertIsNotNone(json.loads(r_err.stdout)["error"])


if __name__ == "__main__":
    unittest.main()
