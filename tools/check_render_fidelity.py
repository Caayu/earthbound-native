#!/usr/bin/env python3
"""
EarthBound Native — Classic Pixel-Art Rendering Fidelity Validator

Inspects uncompressed 24/32-bit BMP captures produced by earthbound-native
(with --no-hud) and verifies ADR-0002 Classic presentation invariants across
100% of pixels (fast vectorized bytes checks supporting up to 8K 7680x4320):
- Exact output dimensions and centered ViewportLayout (1:1 square or 8:7 PAR).
- Zero blur: every viewport pixel belongs strictly to the scene's discrete palette.
- Zero shimmering (1:1): every logical texel is a uniform S x S block.
- 8:7 PAR: identical scanlines across every S-row band and bounded DAR error.
- Unobstructed RGBY corner alignment markers and uniform margin color (6, 8, 12).
- Motion scene tear-bar check: identical white bar x-columns across clear bands.
- Reconstructed 256x224 logical framebuffer SHA-256 for cross-resolution invariance.
- Optional downsampled PNG preview output (stdlib zlib/struct only).

Uses only the Python 3.10+ standard library.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import struct
import sys
import zlib
from pathlib import Path
from typing import BinaryIO

EXIT_OK = 0
EXIT_FAIL = 1
EXIT_ERROR = 2

SRC_W = 256
SRC_H = 224
MARGIN_RGB = (6, 8, 12)
MARGIN_BGR = bytes((MARGIN_RGB[2], MARGIN_RGB[1], MARGIN_RGB[0]))

CORNER_TL = (240, 84, 84)
CORNER_TR = (72, 208, 128)
CORNER_BL = (82, 168, 248)
CORNER_BR = (248, 204, 72)
BORDER_WHITE_BGR = bytes((248, 238, 232))

# Exact match to kPalette in src/presentation/demo_scene.cpp (39 colors).
SCENE_PALETTE_RGB: frozenset[tuple[int, int, int]] = frozenset(
    {
        (14, 18, 28),
        (8, 10, 16),
        (26, 34, 52),
        (38, 48, 70),
        (46, 62, 92),
        (120, 150, 200),
        (70, 94, 134),
        (232, 238, 248),
        (20, 26, 40),
        (86, 114, 158),
        (236, 242, 250),
        (156, 178, 210),
        (74, 214, 242),
        (240, 84, 84),
        (72, 208, 128),
        (82, 168, 248),
        (248, 204, 72),
        (200, 100, 32),
        (172, 86, 32),
        (144, 72, 32),
        (116, 58, 32),
        (88, 44, 32),
        (60, 30, 32),
        (232, 232, 232),
        (240, 208, 64),
        (64, 212, 224),
        (68, 204, 108),
        (212, 88, 216),
        (232, 76, 76),
        (72, 128, 236),
        (24, 28, 40),
        (0, 0, 0),
        (36, 36, 36),
        (72, 72, 72),
        (108, 108, 108),
        (144, 144, 144),
        (180, 180, 180),
        (216, 216, 216),
        (252, 252, 252),
    }
)
SCENE_PALETTE_BGR: frozenset[bytes] = frozenset(bytes((b, g, r)) for (r, g, b) in SCENE_PALETTE_RGB)


def compute_viewport(out_w: int, out_h: int, aspect: str) -> tuple[int, int, int, int, int]:
    """Mirror src/presentation/viewport.cpp -> (x, y, w, h, scale)."""
    if aspect in ("square", "1:1"):
        scale = min(out_w // SRC_W, out_h // SRC_H)
        if scale >= 1:
            dw, dh = SRC_W * scale, SRC_H * scale
            return (out_w - dw) // 2, (out_h - dh) // 2, dw, dh, scale
        aw, ah = SRC_W, SRC_H
    elif aspect in ("8:7", "par"):
        max_sy_h = out_h // SRC_H
        max_sy_w = (out_w * 7) // (SRC_W * 8)
        scale = min(max_sy_h, max_sy_w)

        def rw(sy: int) -> int:
            return (SRC_W * sy * 8 + 3) // 7

        while scale < max_sy_h and rw(scale + 1) <= out_w:
            scale += 1
        while scale > 0 and rw(scale) > out_w:
            scale -= 1
        if scale >= 1:
            dw, dh = rw(scale), SRC_H * scale
            return (out_w - dw) // 2, (out_h - dh) // 2, dw, dh, scale
        aw, ah = SRC_W * 8, SRC_H * 7
    else:
        raise ValueError(f"Unsupported aspect mode: {aspect!r}")

    if out_w * ah <= out_h * aw:
        dw = out_w
        dh = max(1, min(out_h, (out_w * ah + aw // 2) // aw))
    else:
        dh = out_h
        dw = max(1, min(out_w, (out_h * aw + ah // 2) // ah))
    return (out_w - dw) // 2, (out_h - dh) // 2, dw, dh, 0


class BmpReader:
    def __init__(self, fp: BinaryIO) -> None:
        self.fp = fp
        hdr = fp.read(54)
        if len(hdr) < 54 or hdr[:2] != b"BM":
            raise ValueError("Not a valid BMP file")
        self.offset = struct.unpack_from("<I", hdr, 10)[0]
        self.width, raw_h = struct.unpack_from("<ii", hdr, 18)
        self.bpp = struct.unpack_from("<H", hdr, 28)[0]
        self.compression = struct.unpack_from("<I", hdr, 30)[0]
        if self.bpp not in (24, 32):
            raise ValueError(f"Unsupported BMP bpp: {self.bpp}")
        if self.compression not in (0, 3):  # BI_RGB or BI_BITFIELDS (SDL3 32bpp BGRA)
            raise ValueError(f"Unsupported BMP compression: {self.compression}")
        self.top_down = raw_h < 0
        self.height = abs(raw_h)
        if self.width <= 0 or self.height <= 0:
            raise ValueError("Invalid BMP dimensions")
        self.bypp = self.bpp // 8
        self.stride = ((self.width * self.bpp + 31) // 32) * 4

    def read_bgr_row(self, y: int) -> bytes:
        sy = y if self.top_down else (self.height - 1 - y)
        self.fp.seek(self.offset + sy * self.stride)
        raw = self.fp.read(self.width * self.bypp)
        if len(raw) != self.width * self.bypp:
            raise ValueError(f"Truncated BMP row at y={y}")
        if self.bypp == 3:
            return raw
        ba = bytearray(raw)
        del ba[3::4]
        return bytes(ba)


def _write_png_from_bgr_rows(rows_bgr: list[bytes], width: int, out_path: Path) -> None:
    height = len(rows_bgr)
    raw = bytearray()
    for bgr in rows_bgr:
        raw.append(0)
        rgb = bytearray(width * 3)
        rgb[0::3] = bgr[2::3]
        rgb[1::3] = bgr[1::3]
        rgb[2::3] = bgr[0::3]
        raw.extend(rgb)

    def chunk(tag: bytes, payload: bytes) -> bytes:
        return (
            struct.pack(">I", len(payload))
            + tag
            + payload
            + struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF)
        )

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_bytes(
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", ihdr)
        + chunk(b"IDAT", zlib.compress(bytes(raw), 3))
        + chunk(b"IEND", b"")
    )


def _bgr_to_rgb(px: bytes) -> list[int]:
    return [px[2], px[1], px[0]]


def check_bmp(
    bmp_path: Path,
    *,
    aspect: str = "square",
    scene: str = "calibration",
    expected_size: tuple[int, int] | None = None,
    check_margins: bool = True,
    max_dar_error: float = 0.005,
    preview_png: Path | None = None,
    preview_step: int | None = None,
) -> dict[str, object]:
    issues: list[str] = []
    with bmp_path.open("rb") as fp:
        bmp = BmpReader(fp)
        w, h = bmp.width, bmp.height
        if expected_size is not None and (w, h) != expected_size:
            issues.append(f"size mismatch: got {w}x{h}, expected {expected_size[0]}x{expected_size[1]}")

        vx, vy, vw, vh, scale = compute_viewport(w, h, aspect)
        if scale < 1:
            issues.append(f"output {w}x{h} is smaller than 1x source (downscaled)")

        is_square = aspect in ("square", "1:1")
        ideal_dar = (SRC_W / SRC_H) if is_square else ((SRC_W * 8.0) / (SRC_H * 7.0))
        actual_dar = vw / vh if vh > 0 else 0.0
        dar_error = abs(actual_dar - ideal_dar) / ideal_dar if ideal_dar > 0 else 0.0
        if dar_error > max_dar_error:
            issues.append(f"DAR error {dar_error:.6f} exceeds {max_dar_error:.6f}")

        margin_mismatches = 0
        vertical_mismatches = 0
        horizontal_mismatches = 0
        palette_violations = 0
        sample_palette_bad: list[list[int]] = []
        tear_mismatches = 0

        full_margin_row = MARGIN_BGR * w
        left_margin = MARGIN_BGR * vx
        right_margin = MARGIN_BGR * (w - (vx + vw))

        # Check top/bottom margins + optional preview collection.
        step = preview_step
        if preview_png is not None and step is None:
            step = max(1, w // 1280)
        preview_rows: list[bytes] = []

        def maybe_capture_preview(y: int, row: bytes) -> None:
            if preview_png is None or step is None:
                return
            if y % step == 0 and (y // step) < (h // step):
                if step == 1:
                    preview_rows.append(row)
                else:
                    ow = w // step
                    sampled = bytearray(ow * 3)
                    s3 = step * 3
                    sampled[0::3] = row[0 : ow * s3 : s3]
                    sampled[1::3] = row[1 : ow * s3 : s3]
                    sampled[2::3] = row[2 : ow * s3 : s3]
                    preview_rows.append(bytes(sampled))

        for y in range(0, vy):
            row = bmp.read_bgr_row(y)
            if check_margins and row != full_margin_row:
                margin_mismatches += 1
            maybe_capture_preview(y, row)

        reconstructed = bytearray(SRC_W * SRC_H * 3)
        tear_reference: tuple[int, ...] | None = None
        tear_rows_checked = 0
        tear_logical_rows = set(range(2, 18)) | set(range(60, 93)) | set(range(132, 165)) | set(range(207, 222))

        if scale >= 1:
            centers_x = [int((fx + 0.5) * vw / SRC_W) for fx in range(SRC_W)]
            for fy in range(SRC_H):
                y0 = vy + fy * scale
                row0_full = bmp.read_bgr_row(y0)
                if check_margins:
                    if vx > 0 and row0_full[: vx * 3] != left_margin:
                        margin_mismatches += 1
                    if vx + vw < w and row0_full[(vx + vw) * 3 :] != right_margin:
                        margin_mismatches += 1
                vp0 = row0_full[vx * 3 : (vx + vw) * 3]
                maybe_capture_preview(y0, row0_full)

                for dy in range(1, scale):
                    rf = bmp.read_bgr_row(y0 + dy)
                    if check_margins:
                        if vx > 0 and rf[: vx * 3] != left_margin:
                            margin_mismatches += 1
                        if vx + vw < w and rf[(vx + vw) * 3 :] != right_margin:
                            margin_mismatches += 1
                    if rf[vx * 3 : (vx + vw) * 3] != vp0:
                        vertical_mismatches += 1
                    maybe_capture_preview(y0 + dy, rf)

                dst_off = fy * SRC_W * 3
                if is_square:
                    blk_bytes = scale * 3
                    for fx in range(SRC_W):
                        chunk = vp0[fx * blk_bytes : (fx + 1) * blk_bytes]
                        px = chunk[:3]
                        if chunk != px * scale:
                            horizontal_mismatches += 1
                        if px not in SCENE_PALETTE_BGR:
                            palette_violations += 1
                            if len(sample_palette_bad) < 5:
                                sample_palette_bad.append(_bgr_to_rgb(px))
                        reconstructed[dst_off + fx * 3 : dst_off + fx * 3 + 3] = (px[2], px[1], px[0])
                else:
                    # Verify every single pixel in the 8:7 row belongs to the discrete palette
                    # (zero blur/blending) and check minimum run width against floor(vw / SRC_W).
                    min_run = vw // SRC_W
                    prev_px = vp0[0:3]
                    run_len = 1
                    seen_bad_in_row: set[bytes] = set()
                    if prev_px not in SCENE_PALETTE_BGR:
                        palette_violations += 1
                        seen_bad_in_row.add(prev_px)
                    for px_i in range(1, vw):
                        px = vp0[px_i * 3 : px_i * 3 + 3]
                        if px == prev_px:
                            run_len += 1
                        else:
                            if run_len < min_run:
                                horizontal_mismatches += 1
                            prev_px = px
                            run_len = 1
                            if px not in SCENE_PALETTE_BGR:
                                palette_violations += 1
                                if len(sample_palette_bad) < 5 and px not in seen_bad_in_row:
                                    sample_palette_bad.append(_bgr_to_rgb(px))
                                    seen_bad_in_row.add(px)
                    if run_len < min_run:
                        horizontal_mismatches += 1

                    for fx, cx in enumerate(centers_x):
                        px = vp0[cx * 3 : cx * 3 + 3]
                        reconstructed[dst_off + fx * 3 : dst_off + fx * 3 + 3] = (px[2], px[1], px[0])

                if scene == "motion" and fy in tear_logical_rows:
                    white_xs = tuple(
                        px_i
                        for px_i in range(scale * 2, vw - scale * 2)
                        if vp0[px_i * 3 : px_i * 3 + 3] == BORDER_WHITE_BGR
                    )
                    tear_rows_checked += 1
                    if not white_xs:
                        tear_mismatches += 1
                    elif tear_reference is None:
                        tear_reference = white_xs
                    elif white_xs != tear_reference:
                        tear_mismatches += 1

        for y in range(vy + vh, h):
            row = bmp.read_bgr_row(y)
            if check_margins and row != full_margin_row:
                margin_mismatches += 1
            maybe_capture_preview(y, row)

        if preview_png is not None and step is not None and preview_rows:
            _write_png_from_bgr_rows(preview_rows, w // step, preview_png)

    # Verify the four corner markers on the reconstructed 256x224 framebuffer.
    def rec_rgb(fx: int, fy: int) -> tuple[int, int, int]:
        i = (fy * SRC_W + fx) * 3
        return (reconstructed[i], reconstructed[i + 1], reconstructed[i + 2])

    corners_ok = (
        rec_rgb(0, 0) == CORNER_TL
        and rec_rgb(SRC_W - 1, 0) == CORNER_TR
        and rec_rgb(0, SRC_H - 1) == CORNER_BL
        and rec_rgb(SRC_W - 1, SRC_H - 1) == CORNER_BR
    )
    if scale >= 1 and not corners_ok:
        issues.append(
            f"corner mismatch: TL={rec_rgb(0,0)} TR={rec_rgb(SRC_W-1,0)} "
            f"BL={rec_rgb(0,SRC_H-1)} BR={rec_rgb(SRC_W-1,SRC_H-1)}"
        )
    if margin_mismatches:
        issues.append(f"margin_mismatches={margin_mismatches}")
    if vertical_mismatches:
        issues.append(f"vertical_mismatches={vertical_mismatches}")
    if horizontal_mismatches:
        issues.append(f"horizontal_mismatches={horizontal_mismatches}")
    if palette_violations:
        issues.append(f"palette_violations={palette_violations} sample={sample_palette_bad}")
    if tear_mismatches:
        issues.append(f"tear_mismatches={tear_mismatches}")

    recon_sha = hashlib.sha256(bytes(reconstructed)).hexdigest()
    return {
        "schema_version": 1,
        "ok": len(issues) == 0,
        "file": bmp_path.name,
        "width": w,
        "height": h,
        "aspect": aspect,
        "scene": scene,
        "viewport": {"x": vx, "y": vy, "width": vw, "height": vh, "scale": scale},
        "dar_error": round(dar_error, 8),
        "margin_mismatches": margin_mismatches,
        "vertical_mismatches": vertical_mismatches,
        "horizontal_mismatches": horizontal_mismatches,
        "palette_violations": palette_violations,
        "tear_rows_checked": tear_rows_checked,
        "tear_mismatches": tear_mismatches,
        "corners_ok": corners_ok,
        "reconstructed_256x224_sha256": recon_sha,
        "issues": issues,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Validate BMP render capture for ADR-0002 fidelity.")
    parser.add_argument("bmp", type=Path, help="Path to input BMP file.")
    parser.add_argument("--aspect", choices=("square", "1:1", "8:7", "par"), default="square")
    parser.add_argument("--scene", choices=("calibration", "grid", "motion", "native"), default="calibration")
    parser.add_argument("--expected-size", default="", help="Optional WxH check.")
    parser.add_argument("--skip-margins", action="store_true", help="Skip margin check (e.g. HUD present).")
    parser.add_argument("--preview-png", type=Path, default=None, help="Optional downsampled PNG output.")
    parser.add_argument("--preview-step", type=int, default=None, help="Integer downsample step for preview.")
    parser.add_argument("--json", action="store_true", dest="as_json")
    args = parser.parse_args(argv)

    exp: tuple[int, int] | None = None
    if args.expected_size:
        parts = args.expected_size.lower().split("x")
        if len(parts) != 2:
            print("[fidelity] ERROR: --expected-size must be WxH", file=sys.stderr)
            return EXIT_ERROR
        exp = (int(parts[0]), int(parts[1]))

    try:
        report = check_bmp(
            args.bmp,
            aspect=args.aspect,
            scene=args.scene,
            expected_size=exp,
            check_margins=not args.skip_margins,
            preview_png=args.preview_png,
            preview_step=args.preview_step,
        )
    except Exception as exc:
        if args.as_json:
            print(json.dumps({"ok": False, "error": str(exc)}, indent=2))
        else:
            print(f"[fidelity] ERROR: {exc}", file=sys.stderr)
        return EXIT_ERROR

    if args.as_json:
        print(json.dumps(report, indent=2))
    elif report["ok"]:
        vp = report["viewport"]
        print(
            f"[fidelity] OK: {report['file']} ({report['width']}x{report['height']} "
            f"{report['aspect']} {report['scene']} scale={vp['scale']}x "
            f"sha={str(report['reconstructed_256x224_sha256'])[:12]})"
        )
    else:
        print(f"[fidelity] FAIL: {report['file']}: {', '.join(report['issues'])}", file=sys.stderr)

    return EXIT_OK if report["ok"] else EXIT_FAIL


if __name__ == "__main__":
    raise SystemExit(main())
