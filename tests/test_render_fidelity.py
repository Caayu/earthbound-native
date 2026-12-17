"""Unit tests for tools/check_render_fidelity.py (synthetic BMP fixtures only)."""

from __future__ import annotations

import struct
import sys
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT / "tools"))

import check_render_fidelity as crf  # noqa: E402


def _make_synthetic_fb(scene: str = "calibration", bar_x: int = 80) -> list[list[tuple[int, int, int]]]:
    bg = (14, 18, 28)
    fb = [[bg for _ in range(crf.SRC_W)] for _ in range(crf.SRC_H)]
    for x in range(crf.SRC_W):
        fb[0][x] = (232, 238, 248)
        fb[crf.SRC_H - 1][x] = (232, 238, 248)
    for y in range(crf.SRC_H):
        fb[y][0] = (232, 238, 248)
        fb[y][crf.SRC_W - 1] = (232, 238, 248)
    if scene == "motion":
        for y in range(1, crf.SRC_H - 1):
            for dx in range(4):
                fb[y][bar_x + dx] = (232, 238, 248)
    fb[0][0] = crf.CORNER_TL
    fb[0][crf.SRC_W - 1] = crf.CORNER_TR
    fb[crf.SRC_H - 1][0] = crf.CORNER_BL
    fb[crf.SRC_H - 1][crf.SRC_W - 1] = crf.CORNER_BR
    return fb


def _write_scaled_bmp(
    path: Path,
    fb: list[list[tuple[int, int, int]]],
    out_w: int,
    out_h: int,
    aspect: str = "square",
    bpp: int = 32,
    corrupt_px: tuple[int, int, tuple[int, int, int]] | None = None,
) -> None:
    vx, vy, vw, vh, scale = crf.compute_viewport(out_w, out_h, aspect)
    bypp = bpp // 8
    stride = ((out_w * bpp + 31) // 32) * 4
    img_size = stride * out_h
    hdr = struct.pack(
        "<2sIHHI IiiHHIIiiII",
        b"BM", 54 + img_size, 0, 0, 54,
        40, out_w, -out_h, 1, bpp, 0, img_size, 2835, 2835, 0, 0,
    )
    buf = bytearray(hdr)
    for y in range(out_h):
        row = bytearray(stride)
        for x in range(out_w):
            if vx <= x < vx + vw and vy <= y < vy + vh:
                fx = min(crf.SRC_W - 1, int(((x - vx) + 0.5) * crf.SRC_W / vw))
                fy = (y - vy) // scale
                r, g, b = fb[fy][fx]
            else:
                r, g, b = crf.MARGIN_RGB
            if corrupt_px is not None and corrupt_px[0] == x and corrupt_px[1] == y:
                r, g, b = corrupt_px[2]
            i = x * bypp
            row[i], row[i + 1], row[i + 2] = b, g, r
            if bypp == 4:
                row[i + 3] = 255
        buf.extend(row)
    path.write_bytes(bytes(buf))


class TestRenderFidelity(unittest.TestCase):
    def test_crisp_1080p_square_and_par_pass_with_matching_hash(self) -> None:
        fb = _make_synthetic_fb("motion", bar_x=100)
        with tempfile.TemporaryDirectory() as tmp:
            t = Path(tmp)
            sq = t / "sq.bmp"
            par = t / "par.bmp"
            png = t / "sq.png"
            _write_scaled_bmp(sq, fb, 1920, 1080, "square")
            _write_scaled_bmp(par, fb, 1920, 1080, "8:7")

            r_sq = crf.check_bmp(sq, aspect="square", scene="motion", preview_png=png, preview_step=4)
            r_par = crf.check_bmp(par, aspect="8:7", scene="motion")
            self.assertTrue(r_sq["ok"], r_sq["issues"])
            self.assertTrue(r_par["ok"], r_par["issues"])
            self.assertEqual(r_sq["reconstructed_256x224_sha256"], r_par["reconstructed_256x224_sha256"])
            self.assertEqual(r_sq["tear_mismatches"], 0)
            self.assertGreater(r_sq["tear_rows_checked"], 90)
            self.assertTrue(png.read_bytes().startswith(b"\x89PNG\r\n\x1a\n"))

    def test_detects_blur_shimmer_margin_and_tear_split(self) -> None:
        fb = _make_synthetic_fb("motion", bar_x=80)
        with tempfile.TemporaryDirectory() as tmp:
            t = Path(tmp)
            # Single blended (off-palette) pixel at 1x (512x448 -> 2x, vp 0,0).
            blur = t / "blur.bmp"
            _write_scaled_bmp(blur, fb, 512, 448, "square", corrupt_px=(20, 20, (123, 123, 123)))
            rb = crf.check_bmp(blur, aspect="square", scene="calibration")
            self.assertFalse(rb["ok"])
            self.assertGreater(rb["palette_violations"], 0)
            self.assertGreater(rb["horizontal_mismatches"], 0)
            self.assertGreater(rb["vertical_mismatches"], 0)

            # Margin corruption in 600x500 (2x, vp 44,26).
            marg = t / "marg.bmp"
            _write_scaled_bmp(marg, fb, 600, 500, "square", corrupt_px=(0, 0, (255, 0, 0)))
            rm = crf.check_bmp(marg, aspect="square", scene="calibration")
            self.assertFalse(rm["ok"])
            self.assertEqual(rm["margin_mismatches"], 1)

            # Simulated mid-frame tear: bottom half shifted right by 10 pixels.
            torn_fb = _make_synthetic_fb("motion", bar_x=80)
            for y in range(132, 165):
                for dx in range(4):
                    torn_fb[y][80 + dx] = (14, 18, 28)
                    torn_fb[y][90 + dx] = (232, 238, 248)
            torn = t / "torn.bmp"
            _write_scaled_bmp(torn, torn_fb, 512, 448, "square")
            rt = crf.check_bmp(torn, aspect="square", scene="motion")
            self.assertFalse(rt["ok"])
            self.assertGreater(rt["tear_mismatches"], 0)


if __name__ == "__main__":
    unittest.main()
