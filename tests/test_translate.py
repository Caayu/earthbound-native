import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from tools.translate import Instruction, decode, parse_listing, translate


class TranslationTests(unittest.TestCase):
    def test_little_endian_and_signed_branch(self):
        data = parse_listing("; test\n ad 34 12 ; data\nD0 FB DB")
        self.assertEqual(decode(data), [
            Instruction(0x8000, 0xAD, 0x1234),
            Instruction(0x8003, 0xD0, 0x8000),
            Instruction(0x8005, 0xDB, 0),
        ])

    def test_direct_conditional_jump(self):
        source = translate("test", bytes.fromhex("D0 02 A9 00 DB"))
        self.assertIn("if (!cpu.zero) goto pc_8004;", source)
        self.assertIn("pc_8004:", source)
        self.assertIn("cpu.a = 0x00;", source)

    def test_invalid_code(self):
        for listing, message in [
            ("", "expected final STP"),
            ("18", "expected final STP"),
            ("DB 18", "unexpected bytes after STP"),
            ("AD 12", r"\$8000: truncated opcode \$AD"),
            ("A9 01 D0 FD DB", r"\$8002: invalid branch target \$8001"),
            ("D0 7F DB", r"invalid branch target \$8081"),
            ("D0 80 DB", r"invalid branch target \$7F82"),
            ("9D 01 FF DB", "cross bank zero"),
        ]:
            with self.subTest(listing=listing), self.assertRaisesRegex(ValueError, message):
                decode(bytes.fromhex(listing))
        with self.assertRaisesRegex(ValueError, "exceeds bank"):
            decode(bytes(32769))

    def test_invalid_source(self):
        with self.assertRaisesRegex(ValueError, "line 2: invalid byte"):
            parse_listing("A9 03\nDB00")
        with self.assertRaisesRegex(ValueError, "program name"):
            translate("bad-name", b"\xdb")

    def test_unsupported_opcode_cli(self):
        with tempfile.TemporaryDirectory() as temp:
            listing = Path(temp) / "invalid.txt"
            listing.write_text("A9 22 22 DB", encoding="utf-8")
            output = listing.with_suffix(".cpp")
            tool = Path(__file__).resolve().parents[1] / "tools" / "translate.py"
            result = subprocess.run(
                [sys.executable, tool, listing, output], capture_output=True, text=True
            )
            self.assertEqual(result.returncode, 1)
            self.assertIn("invalid.txt: $8002: unsupported opcode $22", result.stderr)
            self.assertFalse(output.exists())
