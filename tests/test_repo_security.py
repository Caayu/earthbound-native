"""Automated security tests for .gitignore, .githooks/pre-commit, and check_staged.py.

All tests operate strictly on synthetic files generated in isolated temporary
directories; no proprietary ROM or third-party assets are ever used.
"""

from __future__ import annotations

import hashlib
import json
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

REPO_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT / "tools"))

import check_staged  # noqa: E402
import verify_rom  # noqa: E402


def _git(cwd: Path, *args: str, input_bytes: bytes | None = None) -> subprocess.CompletedProcess[bytes]:
    return subprocess.run(
        ["git", *args],
        cwd=str(cwd),
        input=input_bytes,
        capture_output=True,
        check=False,
    )


def _make_synthetic_snes_rom(
    size: int = 0x10000,
    *,
    hirom: bool = True,
    copier_header: bool = False,
    title: bytes = b"SYNTHETIC TEST ROM   ",
    fill_byte: int = 0x41,
) -> bytes:
    """Create a tiny synthetic buffer with a structurally valid SNES internal header."""
    buf = bytearray([fill_byte] * size)
    hdr = 0xFFC0 if hirom else 0x7FC0
    buf[hdr : hdr + 21] = title[:21].ljust(21, b" ")
    buf[hdr + 0x15] = 0x31 if hirom else 0x20  # map_mode (bit 5 set)
    buf[hdr + 0x16] = 0x02  # ROM + RAM + Battery
    buf[hdr + 0x17] = 0x06  # 64 KiB
    buf[hdr + 0x18] = 0x03  # 8 KiB SRAM
    buf[hdr + 0x19] = 0x01  # USA
    buf[hdr + 0x1A] = 0x33  # extended header
    checksum = 0x1234
    complement = checksum ^ 0xFFFF
    struct.pack_into("<HH", buf, hdr + 0x1C, complement, checksum)
    if copier_header:
        return bytes([fill_byte] * 512) + bytes(buf)
    return bytes(buf)


def _init_temp_repo(root: Path, *, install_hook: bool = True) -> None:
    res = _git(root, "init", "-b", "main")
    if res.returncode != 0:
        raise AssertionError(res.stderr.decode("utf-8", "replace"))
    for key, val in (
        ("user.name", "Test User"),
        ("user.email", "test@example.invalid"),
        ("core.autocrlf", "false"),
    ):
        r = _git(root, "config", "--local", key, val)
        if r.returncode != 0:
            raise AssertionError(r.stderr.decode("utf-8", "replace"))

    shutil.copyfile(REPO_ROOT / ".gitignore", root / ".gitignore")
    shutil.copyfile(REPO_ROOT / ".gitattributes", root / ".gitattributes")
    (root / "tools").mkdir()
    shutil.copyfile(REPO_ROOT / "tools" / "check_staged.py", root / "tools" / "check_staged.py")
    shutil.copyfile(REPO_ROOT / "tools" / "install_hooks.py", root / "tools" / "install_hooks.py")
    (root / ".githooks").mkdir()
    hook_path = root / ".githooks" / "pre-commit"
    hook_path.write_bytes((REPO_ROOT / ".githooks" / "pre-commit").read_bytes())
    hook_path.chmod(0o755)
    if install_hook:
        r = _git(root, "config", "--local", "core.hooksPath", ".githooks")
        if r.returncode != 0:
            raise AssertionError(r.stderr.decode("utf-8", "replace"))


class TestRepositorySecurity(unittest.TestCase):
    def test_pre_commit_hook_uses_lf_line_endings(self) -> None:
        raw = (REPO_ROOT / ".githooks" / "pre-commit").read_bytes()
        self.assertNotIn(b"\r", raw, ".githooks/pre-commit must not contain CR bytes")

    def test_known_rom_hash_matches_verify_rom_constant(self) -> None:
        self.assertIn(verify_rom.EXPECTED_USA_SHA256, check_staged.KNOWN_ROM_SHA256)

    def test_gitignore_case_sensitivity_and_nested_dirs(self) -> None:
        blocked_paths = [
            "Game.SFC",
            "deep/nested/Game.SfC",
            "a/b/c/backup.SMC",
            "sub/patch.IPS",
            "sub/patch.BpS",
            "sub/patch.EBP",
            "sub/patch.XDELTA",
            "deep/save.SRM",
            "deep/slot.SAV",
            "deep/slot.STATE",
            "deep/slot.STATE0",
            "deep/slot.State.Auto",
            "deep/slot.ST3",
            "deep/slot.ZS1",
            "deep/slot.Z09",
            "deep/dump.VRAM",
            "deep/audio.SPC",
            "deep/sample.BRR",
            "deep/tiles.4BPP",
            "deep/archive.ZIP",
            "deep/archive.7Z",
            "deep/blob.BIN",
            "deep/blob.DAT",
            "deep/blob.RAW",
            "deep/app.EXE",
            "deep/lib.DLL",
            "deep/libfoo.SO.1.2",
            "deep/shot.PNG",
            "deep/track.WAV",
            ".env",
            ".env.local",
            "sub/secret.KEY",
            "sub/ROMs/readme.txt",
            "a/b/EXTRACTED/info.md",
            "a/b/Assets_Extracted/x.txt",
            "a/b/PROPRIETARY/file.txt",
            "a/b/Saves/slot.txt",
            "a/b/Candidates/repo/main.py",
            "a/b/Dumps/out.txt",
            "poc/run/log.txt",
            "a/b/poc/run/log.txt",
            "a/b/PoC/Assets/sprite.txt",
            "a/b/poc/extracted/x.txt",
            "nested/build/output.txt",
            "nested/build-release/output.txt",
            "nested/__pycache__/mod.pyc",
        ]
        allowed_paths = [
            "AGENTS.md",
            "GEMINI.md",
            "THIRD_PARTY_NOTICES.md",
            ".gitignore",
            ".gitattributes",
            ".env.example",
            ".githooks/pre-commit",
            "docs/STATUS.md",
            "docs/testing/README.md",
            "docs/decisions/ADR-0001.md",
            "docs/audit/2026-12-17.md",
            "tools/verify_rom.py",
            "tools/check_staged.py",
            "tests/test_repo_security.py",
            "src/save/manager.cpp",
            "src/states/menu.cpp",
        ]

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _init_temp_repo(root, install_hook=False)
            for ignorecase in ("false", "true"):
                all_paths = blocked_paths + allowed_paths
                payload = b"\x00".join(p.encode("utf-8") for p in all_paths) + b"\x00"
                res = _git(
                    root,
                    "-c",
                    f"core.ignorecase={ignorecase}",
                    "check-ignore",
                    "--no-index",
                    "--stdin",
                    "-z",
                    input_bytes=payload,
                )
                self.assertIn(res.returncode, (0, 1), res.stderr.decode("utf-8", "replace"))
                ignored = {p.decode("utf-8") for p in res.stdout.split(b"\x00") if p}
                missing = [p for p in blocked_paths if p not in ignored]
                unexpected = [p for p in allowed_paths if p in ignored]
                self.assertEqual(
                    missing,
                    [],
                    f"Expected paths to be ignored (core.ignorecase={ignorecase}): {missing}",
                )
                self.assertEqual(
                    unexpected,
                    [],
                    f"Expected paths NOT to be ignored (core.ignorecase={ignorecase}): {unexpected}",
                )

    def test_install_hooks_configure_and_check(self) -> None:
        script = str(REPO_ROOT / "tools" / "install_hooks.py")
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _init_temp_repo(root, install_hook=False)

            before = subprocess.run(
                [sys.executable, script, "--check", "--repo-root", str(root)],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(before.returncode, 1)

            install = subprocess.run(
                [sys.executable, script, "--repo-root", str(root)],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(install.returncode, 0, install.stderr)

            after = subprocess.run(
                [sys.executable, script, "--check", "--repo-root", str(root)],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(after.returncode, 0, after.stderr)

    def test_pre_commit_hook_end_to_end(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _init_temp_repo(root, install_hook=True)

            # 1. Clean initial commit (unborn HEAD), including spaces and docs/testing/
            (root / "docs" / "testing").mkdir(parents=True)
            (root / "docs" / "testing" / "README.md").write_text("# Tests\n", encoding="utf-8")
            (root / ".env.example").write_text("KEY=value\n", encoding="utf-8")
            (root / "docs" / "notes (clean).md").write_text("PATCH note text\n", encoding="utf-8")
            self.assertEqual(_git(root, "add", ".").returncode, 0)
            self.assertEqual(
                _git(root, "update-index", "--chmod=+x", ".githooks/pre-commit").returncode, 0
            )
            ok_commit = _git(root, "commit", "-m", "chore: initial clean commit")
            self.assertEqual(
                ok_commit.returncode,
                0,
                ok_commit.stdout.decode("utf-8", "replace")
                + ok_commit.stderr.decode("utf-8", "replace"),
            )

            def assert_blocked(rel_path: str, content: bytes, expected_rules: set[str]) -> None:
                target = root / rel_path
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(content)
                add = _git(root, "add", "-f", "--", rel_path)
                self.assertEqual(add.returncode, 0, add.stderr.decode("utf-8", "replace"))
                report = check_staged.inspect_staged(root)
                self.assertFalse(report["ok"], f"Expected violation for {rel_path}")
                rules = {v["rule"] for v in report["violations"]}  # type: ignore[index]
                self.assertTrue(
                    expected_rules.issubset(rules),
                    f"For {rel_path}, expected rules {expected_rules}, got {rules}",
                )
                commit = _git(root, "commit", "-m", f"test: should block {rel_path}")
                self.assertNotEqual(commit.returncode, 0, f"Hook failed to block {rel_path}")
                _git(root, "reset", "HEAD", "--", rel_path)
                target.unlink(missing_ok=True)

            # 2. Forced-staged ROM with uppercase extension and spaces
            assert_blocked(
                "nested/EarthBound (Synthetic).SFC",
                b"placeholder",
                {"forbidden_extension", "gitignored_file_staged"},
            )
            # 3. File inside nested protected directory (mixed case)
            assert_blocked(
                "sub/ROMs/notes.txt",
                b"hello\n",
                {"forbidden_directory", "gitignored_file_staged"},
            )
            # 4. Numbered save states & secrets & OS junk
            assert_blocked("slot.State.Auto", b"x", {"forbidden_filename", "gitignored_file_staged"})
            assert_blocked("slot.ST0", b"x", {"forbidden_filename", "gitignored_file_staged"})
            assert_blocked(".env", b"SECRET=1\n", {"forbidden_filename", "gitignored_file_staged"})
            assert_blocked("Thumbs.db", b"x", {"forbidden_filename", "gitignored_file_staged"})
            # 5. Oversized plain-text file disguised as .txt
            assert_blocked(
                "docs/huge.txt",
                b"A" * (check_staged.DEFAULT_MAX_FILE_BYTES + 1),
                {"file_too_large"},
            )
            # 6. Binary content disguised as .txt
            assert_blocked("docs/bin.txt", b"abc\x00def", {"binary_content"})
            # 7. Magic bytes disguised as .txt
            assert_blocked("docs/m1.txt", b"PATCH\x00\x01EOF", {"forbidden_magic"})
            assert_blocked("docs/m2.txt", b"BPS1\x80\x81\x82", {"forbidden_magic"})
            assert_blocked("docs/m3.txt", b"UPS1\x80\x81\x82", {"forbidden_magic"})
            assert_blocked(
                "docs/m4.txt",
                b"SNES-SPC700 Sound File Data v0.30",
                {"forbidden_magic"},
            )
            assert_blocked("docs/m5.txt", b"PK\x03\x04\x14\x00", {"forbidden_magic"})
            assert_blocked("docs/m6.txt", b"\x7fELF\x02\x01\x01\x00", {"forbidden_magic"})
            assert_blocked("docs/m7.txt", b"MZ\x90\x00\x03\x00", {"forbidden_magic"})
            # 8. Synthetic SNES HiROM, LoROM, and headered HiROM disguised as ASCII .txt
            assert_blocked(
                "docs/hirom.txt",
                _make_synthetic_snes_rom(0x10000, hirom=True, copier_header=False),
                {"snes_header_detected"},
            )
            assert_blocked(
                "docs/lorom.txt",
                _make_synthetic_snes_rom(0x8000, hirom=False, copier_header=False),
                {"snes_header_detected"},
            )
            assert_blocked(
                "docs/headered.txt",
                _make_synthetic_snes_rom(0x10000, hirom=True, copier_header=True),
                {"snes_header_detected"},
            )
            # 9. CRLF line endings inside shell hook (inject raw blob bypassing .gitattributes)
            for rel_path, mode in ((".githooks/extra-hook", "100755"), ("tools/helper.sh", "100644")):
                blob = _git(
                    root,
                    "hash-object",
                    "-w",
                    "--no-filters",
                    "--stdin",
                    input_bytes=b"#!/bin/sh\r\necho hi\r\n",
                )
                self.assertEqual(blob.returncode, 0)
                oid = blob.stdout.decode("ascii").strip()
                self.assertEqual(
                    _git(
                        root,
                        "update-index",
                        "--add",
                        "--cacheinfo",
                        f"{mode},{oid},{rel_path}",
                    ).returncode,
                    0,
                )
                report = check_staged.inspect_staged(root)
                rules = {v["rule"] for v in report["violations"]}  # type: ignore[index]
                self.assertIn("crlf_line_endings", rules)
                self.assertNotEqual(
                    _git(root, "commit", "-m", f"test: block crlf {rel_path}").returncode, 0
                )
                _git(root, "reset", "HEAD", "--", rel_path)

            # 10. Deletion of a tracked file is allowed
            self.assertEqual(_git(root, "rm", "docs/notes (clean).md").returncode, 0)
            rm_commit = _git(root, "commit", "-m", "chore: remove clean note")
            self.assertEqual(rm_commit.returncode, 0, rm_commit.stderr.decode("utf-8", "replace"))

    def test_inspects_staged_blob_not_working_tree(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _init_temp_repo(root, install_hook=True)
            doc = root / "doc.txt"

            # Stage clean content, then corrupt working tree -> commit must pass
            doc.write_bytes(b"clean staged text\n")
            self.assertEqual(_git(root, "add", "doc.txt").returncode, 0)
            doc.write_bytes(b"dirty\x00working-tree")
            res_ok = _git(root, "commit", "-m", "docs: add clean staged blob")
            self.assertEqual(res_ok.returncode, 0, res_ok.stderr.decode("utf-8", "replace"))

            # Stage binary content, then replace working tree with clean text -> must block
            doc.write_bytes(b"bad\x00staged-blob")
            self.assertEqual(_git(root, "add", "doc.txt").returncode, 0)
            doc.write_bytes(b"clean working tree\n")
            res_fail = _git(root, "commit", "-m", "docs: attempt bypass")
            self.assertNotEqual(res_fail.returncode, 0)

    def test_blocks_symlink_and_submodule_index_entries(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _init_temp_repo(root, install_hook=False)
            blob = _git(root, "hash-object", "-w", "--stdin", input_bytes=b"../outside.sfc")
            self.assertEqual(blob.returncode, 0)
            oid = blob.stdout.decode("ascii").strip()

            self.assertEqual(
                _git(root, "update-index", "--add", "--cacheinfo", f"120000,{oid},link.txt").returncode,
                0,
            )
            fake_commit = "1" * 40
            self.assertEqual(
                _git(
                    root, "update-index", "--add", "--cacheinfo", f"160000,{fake_commit},submod"
                ).returncode,
                0,
            )
            report = check_staged.inspect_staged(root)
            rules_by_path = {v["path"]: v["rule"] for v in report["violations"]}  # type: ignore[index]
            self.assertEqual(rules_by_path.get("link.txt"), "symlink_blocked")
            self.assertEqual(rules_by_path.get("submod"), "unapproved_submodule")

    def test_known_rom_hash_raw_headered_and_streaming(self) -> None:
        payload = b"Z" * 0x8000  # 32 KiB synthetic bank-aligned payload
        headered = b"H" * 512 + payload
        digest = hashlib.sha256(payload).hexdigest()

        with mock.patch.dict(check_staged.KNOWN_ROM_SHA256, {digest: "Synthetic ROM"}, clear=True):
            # In-memory raw match
            v_raw = check_staged.check_content_policy("a.txt", payload)
            self.assertIn("known_rom_hash", {v["rule"] for v in v_raw})

            # In-memory headered match
            v_hdr = check_staged.check_content_policy("b.txt", headered)
            self.assertIn("known_rom_hash", {v["rule"] for v in v_hdr})

            # Streaming path when size > max_file_bytes
            with tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                _init_temp_repo(root, install_hook=False)
                (root / "disguised.txt").write_bytes(headered)
                self.assertEqual(_git(root, "add", "disguised.txt").returncode, 0)
                report = check_staged.inspect_staged(root, max_file_bytes=1024)
                rules = {v["rule"] for v in report["violations"]}  # type: ignore[index]
                self.assertIn("file_too_large", rules)
                self.assertIn("known_rom_hash", rules)

    def test_cli_json_and_files_mode(self) -> None:
        script = str(REPO_ROOT / "tools" / "check_staged.py")
        with tempfile.TemporaryDirectory() as tmp:
            tmp_dir = Path(tmp)
            clean = tmp_dir / "clean.txt"
            clean.write_text("hello\n", encoding="utf-8")
            bad = tmp_dir / "ROM.SFC"
            bad.write_bytes(b"abc")

            # Clean absolute path in temp dir must pass without false directory match
            r_ok = subprocess.run(
                [sys.executable, script, "--files", str(clean), "--json"],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(r_ok.returncode, check_staged.EXIT_OK, r_ok.stdout + r_ok.stderr)
            data_ok = json.loads(r_ok.stdout)
            self.assertTrue(data_ok["ok"])
            self.assertEqual(data_ok["mode"], "files")

            # Violation in --files mode
            r_bad = subprocess.run(
                [sys.executable, script, "--files", str(bad), "--json"],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(r_bad.returncode, check_staged.EXIT_VIOLATION)
            data_bad = json.loads(r_bad.stdout)
            self.assertFalse(data_bad["ok"])
            self.assertEqual(data_bad["violation_count"], 1)

            # Non-git directory fails closed with exit code 2 and valid JSON
            r_err = subprocess.run(
                [sys.executable, script, "--staged", "--repo-root", str(tmp_dir), "--json"],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(r_err.returncode, check_staged.EXIT_ERROR)
            data_err = json.loads(r_err.stdout)
            self.assertFalse(data_err["ok"])
            self.assertIsNotNone(data_err["error"])

    def test_tracked_mode_checks_integrity_and_regressions(self) -> None:
        script = str(REPO_ROOT / "tools" / "check_staged.py")
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _init_temp_repo(root, install_hook=False)
            (root / "notes.md").write_text("# Clean\n", encoding="utf-8")
            self.assertEqual(_git(root, "add", ".").returncode, 0)
            self.assertEqual(
                _git(root, "update-index", "--chmod=+x", ".githooks/pre-commit").returncode, 0
            )

            # Clean tracked tree passes
            r_ok = subprocess.run(
                [sys.executable, script, "--tracked", "--repo-root", str(root), "--json"],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(r_ok.returncode, check_staged.EXIT_OK, r_ok.stdout + r_ok.stderr)
            data_ok = json.loads(r_ok.stdout)
            self.assertEqual(data_ok["mode"], "tracked")
            self.assertTrue(data_ok["ok"])
            self.assertEqual(data_ok["checked_count"], 6)

            # Losing executable bit on .githooks/pre-commit is flagged
            self.assertEqual(
                _git(root, "update-index", "--chmod=-x", ".githooks/pre-commit").returncode, 0
            )
            rep_mode = check_staged.inspect_tracked(root)
            self.assertIn(
                "hook_not_executable",
                {v["rule"] for v in rep_mode["violations"]},  # type: ignore[index]
            )
            self.assertEqual(
                _git(root, "update-index", "--chmod=+x", ".githooks/pre-commit").returncode, 0
            )

            # Force-tracked ignored file, symlink, submodule, and missing protection file
            (root / "leaked.SFC").write_bytes(b"synthetic")
            self.assertEqual(_git(root, "add", "-f", "leaked.SFC").returncode, 0)
            blob = _git(root, "hash-object", "-w", "--stdin", input_bytes=b"../escape")
            oid = blob.stdout.decode("ascii").strip()
            self.assertEqual(
                _git(root, "update-index", "--add", "--cacheinfo", f"120000,{oid},sym").returncode,
                0,
            )
            self.assertEqual(
                _git(root, "update-index", "--add", "--cacheinfo", f"160000,{'2' * 40},sub").returncode,
                0,
            )
            self.assertEqual(_git(root, "rm", "--cached", "tools/install_hooks.py").returncode, 0)

            rep_bad = check_staged.inspect_tracked(root)
            rules = {v["rule"] for v in rep_bad["violations"]}  # type: ignore[index]
            self.assertTrue(
                {
                    "forbidden_extension",
                    "gitignored_file_tracked",
                    "symlink_blocked",
                    "unapproved_submodule",
                    "missing_protection_file",
                }.issubset(rules),
                f"Unexpected rules: {rules}",
            )


if __name__ == "__main__":
    unittest.main()
