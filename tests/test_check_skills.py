"""Unit tests for tools/check_skills.py and tools/sync_agent_skills.py (synthetic fixtures only)."""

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
import sync_agent_skills  # noqa: E402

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

VALID_HANDOFF = (
    "# Handoff\n\n"
    "## Current Branch & Commit\n- main\n\n"
    "## Stage Objective\n- Test\n\n"
    "## Completed Work\n- None\n\n"
    "## Work in Progress\n- None\n\n"
    "## Modified Files\n- None\n\n"
    "## Architectural Decisions\n- None\n\n"
    "## Tests & Checks Executed\n- None\n\n"
    "## Known Errors\n- None\n\n"
    "## Blockers\n- None\n\n"
    "## Recommended Next Action\n- Continue\n"
)


def _init_valid_interop_repo(root: Path) -> None:
    skill_dir = root / ".agents" / "skills" / "sample-skill"
    skill_dir.mkdir(parents=True)
    (skill_dir / "SKILL.md").write_bytes(VALID_SKILL.encode("utf-8"))
    (root / "AGENTS.md").write_bytes(b"# AGENTS.md\n\nSingle source of truth.\n")
    (root / "GEMINI.md").write_bytes(
        (
            "# GEMINI.md\n\nSee [AGENTS.md](AGENTS.md) and [docs/HANDOFF.md](docs/HANDOFF.md).\n"
            "See [SKILL.md](.agents/skills/sample-skill/SKILL.md).\n"
        ).encode("utf-8")
    )
    (root / "CLAUDE.md").write_bytes(
        b"# CLAUDE.md\n\n@AGENTS.md\n\nSee [docs/HANDOFF.md](docs/HANDOFF.md).\n"
    )
    (root / "docs").mkdir(exist_ok=True)
    (root / "docs" / "HANDOFF.md").write_bytes(VALID_HANDOFF.encode("utf-8"))
    (root / ".claude").mkdir(exist_ok=True)
    (root / ".claude" / "settings.json").write_bytes(
        b'{\n  "$schema": "https://json.schemastore.org/claude-code-settings.json",\n'
        b'  "permissions": { "deny": ["Bash(git push *)"] }\n}\n'
    )
    (root / ".codex").mkdir(exist_ok=True)
    (root / ".codex" / "config.toml").write_bytes(
        b'approval_policy = "on-request"\nsandbox_mode = "workspace-write"\n'
    )
    res = sync_agent_skills.sync_or_check(root, check_only=False)
    assert res["ok"], res


class TestCheckSkills(unittest.TestCase):
    def test_valid_skill_and_interop_pass(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _init_valid_interop_repo(root)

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

            report = check_skills.check_skills(root, check_interop=False)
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

    def test_detects_adapter_drift_stale_entries_and_bad_agent_configs(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _init_valid_interop_repo(root)

            # Introduce adapter drift and stale adapter skill.
            adapter_md = root / ".claude" / "skills" / "sample-skill" / "SKILL.md"
            adapter_md.write_bytes(b"---\nname: sample-skill\ndescription: drifted\n---\n")
            stale_dir = root / ".claude" / "skills" / "obsolete"
            stale_dir.mkdir(parents=True)
            (stale_dir / "SKILL.md").write_bytes(b"stale\n")

            # Introduce duplicated rule heading, missing @AGENTS.md, incomplete handoff, and forbidden config keys.
            (root / "CLAUDE.md").write_bytes(
                b"# CLAUDE.md\n\n## 1. Non-Negotiable Safety\nDuplicated.\n"
            )
            (root / "docs" / "HANDOFF.md").write_bytes(b"# Handoff\n\n## Blockers\nNone\n")
            (root / ".claude" / "settings.json").write_bytes(
                b'{"model": "pinned", "permissions": {"allow": ["Bash(*)"]}}\n'
            )
            (root / ".codex" / "config.toml").write_bytes(
                b'model = "pinned"\nsandbox_mode = "danger-full-access"\n'
            )

            report = check_skills.check_skills(root)
            self.assertFalse(report["ok"])
            rules = {item["rule"] for item in report["issues"]}  # type: ignore[index]
            self.assertTrue(
                {
                    "adapter_drift",
                    "stale_adapter_entry",
                    "missing_agents_import",
                    "duplicated_governance_rule",
                    "missing_handoff_section",
                    "forbidden_config_key",
                    "excessive_permission",
                }.issubset(rules),
                f"Unexpected rules: {rules}",
            )

            # Running sync restores .claude/skills cleanly without symlinks.
            res = sync_agent_skills.sync_or_check(root, check_only=False)
            self.assertTrue(res["ok"], res)
            self.assertFalse(stale_dir.exists())
            chk = sync_agent_skills.sync_or_check(root, check_only=True)
            self.assertTrue(chk["ok"], chk)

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
        self.assertGreaterEqual(data["skill_count"], 9)


if __name__ == "__main__":
    unittest.main()
