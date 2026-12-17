"""Automated unit and CLI tests for tools/verify_rom.py using synthetic fixtures.

No proprietary ROM images are ever referenced, read, or stored by this suite.
"""

from __future__ import annotations

import contextlib
import hashlib
import io
import json
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib
from pathlib import Path
from unittest import mock

REPO_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT / "tools"))

import verify_rom  # noqa: E402

EXPECTED_TOP_LEVEL_KEYS = {
    "schema_version",
    "status",
    "ok",
    "error_code",
    "error",
    "file_name",
    "file_path",
    "file_extension",
    "raw_size_bytes",
    "has_copier_header",
    "copier_header_bytes",
    "normalized_size_bytes",
    "raw_sha256",
    "hashes_headerless",
    "expected_usa",
    "matches_expected_usa_rom",
    "snes_header",
    "emitted_normalized_copy",
}


def build_synthetic_hirom(
    size: int = 0x10000,
    *,
    title: bytes = b"SYNTHETIC HIROM",
    map_mode: int = 0x31,
    rom_type: int = 0x02,
    rom_size_code: int = 0x06,
    sram_size_code: int = 0x03,
    country_code: int = 0x01,
    developer_id: int = 0x33,
    version: int = 0,
    maker_code: bytes = b"01",
    game_code: bytes = b"ST  ",
    native_nmi: int = 0x8100,
    native_unused: int = 0xDEAD,
    native_irq: int = 0x837B,
    emu_reset: int = 0x8000,
    emu_irq_brk: int = 0x5FFF,
    valid_checksum: bool = True,
    copier_header: bool = False,
) -> bytes:
    """Build a synthetic HiROM binary buffer with controllable header fields."""
    buf = bytearray(size)
    # Deterministic non-zero fill in first page so checksum isn't trivially zero.
    for i in range(0x100):
        buf[i] = (i * 7 + 3) & 0xFF

    base = 0xFFB0
    buf[base : base + 2] = maker_code[:2].ljust(2, b" ")
    buf[base + 2 : base + 6] = game_code[:4].ljust(4, b" ")
    buf[base + 0x0D] = 0x01
    buf[base + 0x0E] = 0x02
    buf[base + 0x0F] = 0x03

    buf[base + 0x10 : base + 0x25] = title[:21].ljust(21, b" ")
    buf[base + 0x25] = map_mode
    buf[base + 0x26] = rom_type
    buf[base + 0x27] = rom_size_code
    buf[base + 0x28] = sram_size_code
    buf[base + 0x29] = country_code
    buf[base + 0x2A] = developer_id
    buf[base + 0x2B] = version

    struct.pack_into("<H", buf, 0xFFEA, native_nmi)
    struct.pack_into("<H", buf, 0xFFEC, native_unused)
    struct.pack_into("<H", buf, 0xFFEE, native_irq)
    struct.pack_into("<HH", buf, 0xFFFC, emu_reset, emu_irq_brk)

    # Seed checksum/complement with 0xFFFF/0x0000 (byte sum invariant: 0x1FE).
    struct.pack_into("<HH", buf, base + 0x2C, 0xFFFF, 0x0000)
    csum = verify_rom.compute_snes_checksum(bytes(buf))
    if valid_checksum:
        struct.pack_into("<HH", buf, base + 0x2C, csum ^ 0xFFFF, csum)
    else:
        struct.pack_into("<HH", buf, base + 0x2C, 0x1111, 0x2222)

    body = bytes(buf)
    if copier_header:
        return bytes([0xAA] * 512) + body
    return body


def _patch_expected(payload: bytes) -> contextlib.ExitStack:
    stack = contextlib.ExitStack()
    stack.enter_context(mock.patch.object(verify_rom, "EXPECTED_SIZE_BYTES", len(payload)))
    stack.enter_context(
        mock.patch.object(verify_rom, "EXPECTED_USA_SHA256", hashlib.sha256(payload).hexdigest())
    )
    stack.enter_context(
        mock.patch.object(
            verify_rom,
            "EXPECTED_USA_SHA1",
            hashlib.sha1(payload, usedforsecurity=False).hexdigest(),
        )
    )
    stack.enter_context(
        mock.patch.object(
            verify_rom,
            "EXPECTED_USA_MD5",
            hashlib.md5(payload, usedforsecurity=False).hexdigest(),
        )
    )
    stack.enter_context(
        mock.patch.object(
            verify_rom,
            "EXPECTED_USA_CRC32",
            f"{zlib.crc32(payload) & 0xFFFFFFFF:08x}",
        )
    )
    return stack


def _run_main(argv: list[str]) -> tuple[int, str, str]:
    stdout = io.StringIO()
    stderr = io.StringIO()
    with contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
        rc = verify_rom.main(argv)
    return rc, stdout.getvalue(), stderr.getvalue()


class TestVerifyRom(unittest.TestCase):
    def assert_schema(self, report: dict[str, object]) -> None:
        self.assertEqual(set(report.keys()), EXPECTED_TOP_LEVEL_KEYS)
        self.assertEqual(report["schema_version"], verify_rom.SCHEMA_VERSION)
        self.assertIsInstance(report["ok"], bool)
        self.assertIsInstance(report["matches_expected_usa_rom"], bool)
        self.assertIn(report["status"], {"ok", "mismatch", "error"})

    def test_header_fields_vectors_and_typo_fix(self) -> None:
        rom = build_synthetic_hirom(
            size=0x10000,
            title=b"TEST GAME\x00  ",
            rom_size_code=0x06,
            sram_size_code=0x03,
            native_nmi=0x8147,
            native_unused=0xBEEF,
            native_irq=0x837B,
            emu_reset=0x8141,
            emu_irq_brk=0x5FFF,
        )
        hdr = verify_rom.parse_hirom_header(rom)
        self.assertEqual(hdr["title"], "TEST GAME")
        self.assertNotIn("rom_Boundary_kb", hdr)
        self.assertEqual(hdr["rom_size_kb"], 64)
        self.assertEqual(hdr["sram_size_kb"], 8)
        self.assertTrue(hdr["has_extended_header"])
        self.assertEqual(hdr["maker_code"], "01")
        self.assertEqual(hdr["game_code"], "ST")
        self.assertEqual(hdr["mapping"], "HiROM")
        self.assertTrue(hdr["fastrom"])
        self.assertTrue(hdr["checksum_valid"])
        vectors = hdr["vectors"]
        self.assertEqual(
            vectors,
            {
                "native_nmi": "0x8147",
                "native_irq": "0x837B",  # 0xFFEE, NOT 0xFFEC (0xBEEF)
                "emulation_reset": "0x8141",
                "emulation_irq_brk": "0x5FFF",
            },
        )

    def test_checksum_power_of_two_and_mirrored_sizes(self) -> None:
        # 0 bytes
        self.assertEqual(verify_rom.compute_snes_checksum(b""), 0)
        # 64 KiB power-of-two
        rom_64k = build_synthetic_hirom(size=0x10000)
        self.assertTrue(verify_rom.parse_hirom_header(rom_64k)["checksum_valid"])
        # 96 KiB mirrored (64 KiB + 2 * 32 KiB)
        rom_96k = bytearray(0x18000)
        rom_96k[0] = 0x10
        rom_96k[0x10000] = 0x25
        self.assertEqual(verify_rom.compute_snes_checksum(bytes(rom_96k)), 0x10 + 2 * 0x25)
        # 3 MiB (24 Mbit) mirrored (2 MiB + 2 * 1 MiB)
        rom_3m = bytearray(0x300000)
        rom_3m[0] = 0x05
        rom_3m[0x200000] = 0x11
        self.assertEqual(verify_rom.compute_snes_checksum(bytes(rom_3m)), 0x05 + 2 * 0x11)
        # Invalid checksum detected
        bad = build_synthetic_hirom(size=0x10000, valid_checksum=False)
        self.assertFalse(verify_rom.parse_hirom_header(bad)["checksum_valid"])

    def test_extended_header_absent_and_bounds_safety(self) -> None:
        rom = build_synthetic_hirom(
            size=0x10000,
            map_mode=0x25,  # ExHiROM SlowROM
            rom_type=0x00,  # ROM only
            rom_size_code=0xFF,  # Corrupt / out-of-range
            sram_size_code=0xFF,  # Corrupt / out-of-range
            developer_id=0x01,  # Not 0x33 -> no extended header
            maker_code=b"XX",
            game_code=b"YYYY",
        )
        hdr = verify_rom.parse_hirom_header(rom)
        self.assertFalse(hdr["has_extended_header"])
        self.assertIsNone(hdr["maker_code"])
        self.assertIsNone(hdr["game_code"])
        self.assertIsNone(hdr["expansion_ram_hex"])
        self.assertIsNone(hdr["special_version_hex"])
        self.assertIsNone(hdr["cart_subtype_hex"])
        self.assertIsNone(hdr["rom_size_kb"])
        self.assertIsNone(hdr["sram_size_kb"])
        self.assertEqual(hdr["mapping"], "ExHiROM")
        self.assertFalse(hdr["fastrom"])
        self.assertEqual(hdr["rom_type_desc"], "ROM only")

    def test_non_usa_text_output_does_not_hardcode_usa_code(self) -> None:
        rom = build_synthetic_hirom(size=0x10000, country_code=0x00, game_code=b"M2  ")
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "jp.sfc"
            p.write_bytes(rom)
            rc, out, _ = _run_main([str(p)])
            self.assertEqual(rc, verify_rom.EXIT_MISMATCH)
            self.assertNotIn("-USA", out)
            self.assertIn("Japan (NTSC)", out)
            self.assertIn("M2 / 01", out)

    def test_copier_header_detected_for_non_24mbit_and_matches_when_verified(self) -> None:
        headerless = build_synthetic_hirom(size=0x10000, copier_header=False)
        headered = bytes([0xAA] * 512) + headerless

        with tempfile.TemporaryDirectory() as tmp, _patch_expected(headerless):
            p_raw = Path(tmp) / "clean.sfc"
            p_hdr = Path(tmp) / "headered.smc"
            p_raw.write_bytes(headerless)
            p_hdr.write_bytes(headered)

            rc_raw, out_raw, err_raw = _run_main([str(p_raw), "--json"])
            self.assertEqual(rc_raw, verify_rom.EXIT_OK)
            self.assertEqual(err_raw, "")
            rep_raw = json.loads(out_raw)
            self.assert_schema(rep_raw)
            self.assertTrue(rep_raw["ok"])
            self.assertFalse(rep_raw["has_copier_header"])
            self.assertEqual(rep_raw["copier_header_bytes"], 0)
            self.assertIsNone(rep_raw["emitted_normalized_copy"])

            rc_hdr, out_hdr, err_hdr = _run_main([str(p_hdr), "--json"])
            self.assertEqual(rc_hdr, verify_rom.EXIT_OK)
            self.assertEqual(err_hdr, "")
            rep_hdr = json.loads(out_hdr)
            self.assert_schema(rep_hdr)
            self.assertTrue(rep_hdr["ok"])
            self.assertTrue(rep_hdr["has_copier_header"])
            self.assertEqual(rep_hdr["copier_header_bytes"], 512)
            self.assertNotEqual(rep_hdr["raw_sha256"], rep_hdr["hashes_headerless"]["sha256"])

    def test_input_and_format_errors_with_consistent_json(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)

            # Missing file -> exit 3
            rc, out, _ = _run_main([str(root / "missing.sfc"), "--json"])
            self.assertEqual(rc, verify_rom.EXIT_INPUT_ERROR)
            rep = json.loads(out)
            self.assert_schema(rep)
            self.assertEqual(rep["error_code"], "file_not_found")

            # Directory -> exit 3
            rc, out, _ = _run_main([str(root), "--json"])
            self.assertEqual(rc, verify_rom.EXIT_INPUT_ERROR)
            rep = json.loads(out)
            self.assert_schema(rep)
            self.assertEqual(rep["error_code"], "not_a_file")

            # Oversized -> exit 3
            big = root / "big.sfc"
            big.write_bytes(b"X" * 2048)
            with mock.patch.object(verify_rom, "MAX_ROM_SIZE_BYTES", 1024):
                rc, out, _ = _run_main([str(big), "--json"])
            self.assertEqual(rc, verify_rom.EXIT_INPUT_ERROR)
            rep = json.loads(out)
            self.assert_schema(rep)
            self.assertEqual(rep["error_code"], "file_too_large")

            # Empty, 512-byte-only, and 32 KiB + 512 -> exit 4 (no traceback)
            for name, data in (
                ("empty.sfc", b""),
                ("only_hdr.smc", b"\x00" * 512),
                ("small_hdr.smc", b"\x00" * (0x8000 + 512)),
            ):
                p = root / name
                p.write_bytes(data)
                rc, out, err = _run_main([str(p), "--json"])
                self.assertEqual(rc, verify_rom.EXIT_INVALID_FORMAT, name)
                self.assertEqual(err, "")
                rep = json.loads(out)
                self.assert_schema(rep)
                self.assertEqual(rep["error_code"], "rom_too_small")
                self.assertIsNone(rep["snes_header"])

    def test_emit_normalized_safety_and_success(self) -> None:
        headerless = build_synthetic_hirom(size=0x10000)
        headered = bytes([0x55] * 512) + headerless

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            src_hdr = root / "src.smc"
            src_hdr.write_bytes(headered)
            src_orig_sha = hashlib.sha256(headered).hexdigest()

            # 1. Mismatch refuses to emit and creates no stray parent directory
            out_mismatch = root / "stray_dir" / "out.sfc"
            rc, out, _ = _run_main([str(src_hdr), "--emit-normalized", str(out_mismatch), "--json"])
            self.assertEqual(rc, verify_rom.EXIT_MISMATCH)
            rep = json.loads(out)
            self.assert_schema(rep)
            self.assertEqual(rep["error_code"], "emit_refused_mismatch")
            self.assertIsNone(rep["emitted_normalized_copy"])
            self.assertFalse(out_mismatch.parent.exists())

            # 2. Same path as input refused even with --force and even on mismatch
            rc, out, _ = _run_main(
                [str(src_hdr), "--emit-normalized", str(src_hdr), "--force", "--json"]
            )
            self.assertEqual(rc, verify_rom.EXIT_OUTPUT_ERROR)
            self.assertEqual(json.loads(out)["error_code"], "output_same_as_input")

            # 3. Directory output refused
            out_dir = root / "existing_dir"
            out_dir.mkdir()
            rc, out, _ = _run_main([str(src_hdr), "--emit-normalized", str(out_dir), "--json"])
            self.assertEqual(rc, verify_rom.EXIT_OUTPUT_ERROR)
            self.assertEqual(json.loads(out)["error_code"], "output_is_directory")

            with _patch_expected(headerless):
                # 4. Existing file refused without --force, overwritten with --force
                out_file = root / "normalized" / "clean.sfc"
                rc, out, _ = _run_main([str(src_hdr), "--emit-normalized", str(out_file), "--json"])
                self.assertEqual(rc, verify_rom.EXIT_OK, out)
                rep = json.loads(out)
                self.assert_schema(rep)
                self.assertEqual(rep["emitted_normalized_copy"], str(out_file.resolve()))
                self.assertEqual(out_file.read_bytes(), headerless)

                rc2, out2, _ = _run_main(
                    [str(src_hdr), "--emit-normalized", str(out_file), "--json"]
                )
                self.assertEqual(rc2, verify_rom.EXIT_OUTPUT_ERROR)
                self.assertEqual(json.loads(out2)["error_code"], "output_exists")

                out_file.write_bytes(b"old")
                rc3, out3, _ = _run_main(
                    [str(src_hdr), "--emit-normalized", str(out_file), "--force", "--json"]
                )
                self.assertEqual(rc3, verify_rom.EXIT_OK, out3)
                self.assertEqual(out_file.read_bytes(), headerless)

                # 5. Inside a Git repo: non-gitignored & .git/ refused; gitignored allowed
                repo = root / "repo"
                repo.mkdir()
                subprocess.run(["git", "init", "-b", "main"], cwd=str(repo), check=True, capture_output=True)
                shutil.copyfile(REPO_ROOT / ".gitignore", repo / ".gitignore")

                bad_repo_out = repo / "docs" / "unignored_dir" / "copy.txt"
                rc_g1, out_g1, _ = _run_main(
                    [str(src_hdr), "--emit-normalized", str(bad_repo_out), "--json"]
                )
                self.assertEqual(rc_g1, verify_rom.EXIT_OUTPUT_ERROR)
                self.assertEqual(json.loads(out_g1)["error_code"], "output_not_gitignored")
                self.assertFalse(bad_repo_out.parent.exists())

                git_dir_out = repo / ".git" / "copy.sfc"
                rc_g2, out_g2, _ = _run_main(
                    [str(src_hdr), "--emit-normalized", str(git_dir_out), "--json"]
                )
                self.assertEqual(rc_g2, verify_rom.EXIT_OUTPUT_ERROR)
                self.assertEqual(json.loads(out_g2)["error_code"], "output_not_gitignored")
                self.assertFalse(git_dir_out.exists())

                good_repo_out = repo / "roms" / "normalized" / "clean.sfc"
                rc_g3, out_g3, _ = _run_main(
                    [str(src_hdr), "--emit-normalized", str(good_repo_out), "--json"]
                )
                self.assertEqual(rc_g3, verify_rom.EXIT_OK, out_g3)
                self.assertEqual(good_repo_out.read_bytes(), headerless)

                # 6. Unheadered verified source also emits cleanly and prints path in text mode
                src_raw = root / "src_raw.sfc"
                src_raw.write_bytes(headerless)
                out_raw = root / "copy_raw.sfc"
                rc_u, out_u, err_u = _run_main([str(src_raw), "--emit-normalized", str(out_raw)])
                self.assertEqual(rc_u, verify_rom.EXIT_OK, err_u)
                self.assertIn("Normalized Copy:", out_u)
                self.assertEqual(out_raw.read_bytes(), headerless)

            # Source ROM must remain completely untouched
            self.assertEqual(hashlib.sha256(src_hdr.read_bytes()).hexdigest(), src_orig_sha)

    def test_cli_subprocess_usage_and_mismatch(self) -> None:
        script = str(REPO_ROOT / "tools" / "verify_rom.py")
        bad_arg = subprocess.run(
            [sys.executable, script, "--definitely-invalid-flag"],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(bad_arg.returncode, verify_rom.EXIT_USAGE)

        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "synth.sfc"
            p.write_bytes(build_synthetic_hirom(size=0x10000))
            res = subprocess.run(
                [sys.executable, script, str(p), "--json"],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(res.returncode, verify_rom.EXIT_MISMATCH)
            self.assertEqual(res.stderr, "")
            self.assert_schema(json.loads(res.stdout))


if __name__ == "__main__":
    unittest.main()
