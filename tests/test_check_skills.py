"""Unit tests for tools/check_skills.py (synthetic skill fixtures only)."""

from __future__ import annotations

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT / "tools"))

import check_skills  # noqa: E402

VALID_SKILL = (
    "---\n"
    "name: sample-skill\n"
    "description: >-\n"
    "  Run deterministic sample validation when testing Agent Skills discovery.\n"
    "---\n\n"
    "# Sample Skill\n\n"
    "## Activation\n\n- Use when testing.\n\n"
    "## Procedure\n\n1. Run check.\n\n"
    "## Constraints\n\n- Keep synthetic.\n\n"
    "## Acceptance Criteria\n\n- Exit code 0.\n"
)


class TestCheckSkills(unittest.TestCase):
    def test_valid_skill_passes(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            skill_dir = root / ".agents" / "skills" / "sample-skill"
            skill_dir.mkdir(parents=True)
            (skill_dir / "SKILL.md").write_bytes(VALID_SKILL.encode("utf-8"))
            (root / "GEMINI.md").write_text(
                "See [SKILL.md](.agents/skills/sample-skill/SKILL.md).\n",
                encoding="utf-8",
            )

            report = check_skills.check_skills(root)
            self.assertTrue(report["ok"], report["issues"])
            self.assertEqual(report["skill_count"], 1)

    def test_detects_invalid_metadata_crlf_sections_and_drift(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            skills_root = root / ".agents" / "skills"
            bad_dir = skills_root / "wrong-dir"
            bad_dir.mkdir(parents=True)
            (skills_root / "stray.md").write_text("stray\n", encoding="utf-8")
            (bad_dir / "SKILL.md").write_bytes(
                b"---\r\nname: Bad_Name\r\ndescription: short\r\n---\r\n# Title\r\n"
            )
            (skills_root / "empty-dir").mkdir()
            (root / "GEMINI.md").write_text("# Gemini\n", encoding="utf-8")

            report = check_skills.check_skills(root)
            self.assertFalse(report["ok"])
            rules = {item["rule"] for item in report["issues"]}  # type: ignore[index]
            self.assertTrue(
                {
                    "stray_entry",
                    "missing_skill_md",
                    "crlf_line_endings",
                    "invalid_name",
                    "name_dir_mismatch",
                    "description_too_short",
                    "missing_section",
                    "unindexed_skill",
                }.issubset(rules),
                f"Unexpected rules: {rules}",
            )

    def test_cli_validates_repository_skills(self) -> None:
        script = str(REPO_ROOT / "tools" / "check_skills.py")
        proc = subprocess.run(
            [sys.executable, script, "--repo-root", str(REPO_ROOT), "--json"],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(proc.returncode, check_skills.EXIT_OK, proc.stdout + proc.stderr)
        data = json.loads(proc.stdout)
        self.assertTrue(data["ok"])
        self.assertGreaterEqual(data["skill_count"], 4)


if __name__ == "__main__":
    unittest.main()
