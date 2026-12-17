#!/usr/bin/env python3
"""
EarthBound Native — Read-Only ROM Inspector & Normalizer (v0.1.0-A)

Validates a local EarthBound (USA) SNES ROM image without ever modifying or
deleting the source file. Optionally emits a normalized headerless copy of a
verified image into a git-ignored working path.

Exit codes:
  0  ROM matches expected EarthBound (USA) headerless image (and emit succeeded).
  1  ROM was inspected but does not match expected EarthBound (USA) image.
  2  Invalid CLI usage (argparse).
  3  Input error (missing file, not a regular file, too large, or read failure).
  4  Invalid format (too small to contain a SNES HiROM header).
  5  Output error (--emit-normalized refused or write failure).
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

SCHEMA_VERSION = 1

EXIT_OK = 0
EXIT_MISMATCH = 1
EXIT_USAGE = 2
EXIT_INPUT_ERROR = 3
EXIT_INVALID_FORMAT = 4
EXIT_OUTPUT_ERROR = 5

EXPECTED_USA_SHA256 = "a8fe2226728002786d68c27ddddf0b90a894db52e4dfe268fdf72a68cae5f02e"
EXPECTED_USA_SHA1 = "d67a8ef36ef616bc39306aa1b486e1bd3047815a"
EXPECTED_USA_MD5 = "a864b2e5c141d2dec1c4cbed75a42a85"
EXPECTED_USA_CRC32 = "dc9bb451"
EXPECTED_SIZE_BYTES = 3_145_728  # 24 Mbit (3 MiB)
COPIER_HEADER_BYTES = 512
SNES_BANK_ALIGNMENT = 0x8000
MIN_HIROM_BYTES = 0x10000
MAX_ROM_SIZE_BYTES = 16 * 1024 * 1024 + COPIER_HEADER_BYTES  # 16 MiB + 512B copier header
MAX_ROM_SIZE_CODE = 0x10  # 64 MiB upper sanity bound for 1 << code KiB
MAX_SRAM_SIZE_CODE = 0x0C  # 4 MiB upper sanity bound for 1 << code KiB

COUNTRY_NAMES: dict[int, str] = {
    0x00: "Japan (NTSC)",
    0x01: "North America / USA (NTSC)",
    0x02: "Europe (PAL)",
    0x03: "Sweden (PAL)",
    0x04: "Finland (PAL)",
    0x05: "Denmark (PAL)",
    0x06: "France (PAL)",
    0x07: "Netherlands (PAL)",
    0x08: "Spain (PAL)",
    0x09: "Germany (PAL)",
    0x0A: "Italy (PAL)",
    0x0B: "China (PAL)",
    0x0C: "Indonesia (PAL)",
    0x0D: "South Korea (NTSC)",
    0x0E: "Common / International",
    0x0F: "Canada (NTSC)",
    0x10: "Brazil (PAL)",
    0x11: "Australia (PAL)",
}

MAP_MODES: dict[int, str] = {
    0x00: "LoROM",
    0x01: "HiROM",
    0x02: "LoROM + S-DD1",
    0x03: "LoROM + SA-1",
    0x05: "ExHiROM",
    0x0A: "HiROM + SPC7110",
}

ROM_TYPES: dict[int, str] = {
    0x00: "ROM only",
    0x01: "ROM + RAM",
    0x02: "ROM + RAM + Battery",
}


class RomToolError(Exception):
    """Structured error carrying an exit code and stable machine error code."""

    def __init__(self, exit_code: int, error_code: str, message: str) -> None:
        super().__init__(message)
        self.exit_code = exit_code
        self.error_code = error_code
        self.message = message


def _expected_usa_info() -> dict[str, object]:
    return {
        "size_bytes": EXPECTED_SIZE_BYTES,
        "sha256": EXPECTED_USA_SHA256,
        "sha1": EXPECTED_USA_SHA1,
        "md5": EXPECTED_USA_MD5,
        "crc32": EXPECTED_USA_CRC32,
    }


def _empty_report(path: Path) -> dict[str, object]:
    try:
        resolved = str(path.resolve())
    except OSError:
        resolved = str(path)
    return {
        "schema_version": SCHEMA_VERSION,
        "status": "error",
        "ok": False,
        "error_code": None,
        "error": None,
        "file_name": path.name,
        "file_path": resolved,
        "file_extension": path.suffix.lower(),
        "raw_size_bytes": None,
        "has_copier_header": None,
        "copier_header_bytes": None,
        "normalized_size_bytes": None,
        "raw_sha256": None,
        "hashes_headerless": None,
        "expected_usa": _expected_usa_info(),
        "matches_expected_usa_rom": False,
        "snes_header": None,
        "emitted_normalized_copy": None,
    }


def compute_snes_checksum(rom: bytes) -> int:
    """Compute SNES 16-bit ROM checksum using standard power-of-two tail mirroring."""
    length = len(rom)
    if length == 0:
        return 0
    base = 1 << (length.bit_length() - 1)
    total = sum(rom[:base])
    rem = length - base
    if rem > 0:
        tail = rom[base:]
        quotient, leftover = divmod(base, rem)
        total += quotient * sum(tail)
        if leftover:
            total += sum(tail[:leftover])
    return total & 0xFFFF


def parse_hirom_header(rom: bytes) -> dict[str, object]:
    """Parse SNES internal HiROM header (and extended header when developer_id == 0x33)."""
    if len(rom) < MIN_HIROM_BYTES:
        raise ValueError(
            f"ROM too small to contain HiROM header: {len(rom)} bytes "
            f"(minimum {MIN_HIROM_BYTES} bytes)"
        )

    base = 0xFFB0
    title_raw_bytes = rom[base + 0x10 : base + 0x25]
    title_raw = title_raw_bytes.decode("ascii", errors="replace")
    title = title_raw.rstrip(" \x00")
    map_mode = rom[base + 0x25]
    rom_type = rom[base + 0x26]
    rom_size_code = rom[base + 0x27]
    sram_size_code = rom[base + 0x28]
    country_code = rom[base + 0x29]
    developer_id = rom[base + 0x2A]
    mask_rom_version = rom[base + 0x2B]
    checksum_complement, checksum = struct.unpack_from("<HH", rom, base + 0x2C)

    has_extended_header = developer_id == 0x33
    if has_extended_header:
        maker_code: str | None = (
            rom[base : base + 2].decode("ascii", errors="replace").rstrip(" \x00")
        )
        game_code: str | None = (
            rom[base + 2 : base + 6].decode("ascii", errors="replace").rstrip(" \x00")
        )
        expansion_ram_hex: str | None = f"0x{rom[base + 0x0D]:02X}"
        special_version_hex: str | None = f"0x{rom[base + 0x0E]:02X}"
        cart_subtype_hex: str | None = f"0x{rom[base + 0x0F]:02X}"
    else:
        maker_code = None
        game_code = None
        expansion_ram_hex = None
        special_version_hex = None
        cart_subtype_hex = None

    rom_size_kb: int | None = (
        (1 << rom_size_code) if 1 <= rom_size_code <= MAX_ROM_SIZE_CODE else None
    )
    if sram_size_code == 0:
        sram_size_kb: int | None = 0
    elif sram_size_code <= MAX_SRAM_SIZE_CODE:
        sram_size_kb = 1 << sram_size_code
    else:
        sram_size_kb = None

    # 65C816 vector table: native NMI is 0xFFEA, 0xFFEC is unused, native IRQ is 0xFFEE.
    native_nmi = struct.unpack_from("<H", rom, 0xFFEA)[0]
    native_irq = struct.unpack_from("<H", rom, 0xFFEE)[0]
    emu_reset, emu_irq_brk = struct.unpack_from("<HH", rom, 0xFFFC)

    computed_checksum = compute_snes_checksum(rom)
    mode_low = map_mode & 0x0F

    return {
        "header_offset": "0x00FFB0",
        "has_extended_header": has_extended_header,
        "title": title,
        "title_raw": title_raw,
        "maker_code": maker_code,
        "game_code": game_code,
        "map_mode_hex": f"0x{map_mode:02X}",
        "mapping": MAP_MODES.get(mode_low, f"Mode 0x{mode_low:02X}"),
        "fastrom": bool(map_mode & 0x10),
        "rom_type_hex": f"0x{rom_type:02X}",
        "rom_type_desc": ROM_TYPES.get(rom_type, f"0x{rom_type:02X}"),
        "rom_size_code_hex": f"0x{rom_size_code:02X}",
        "rom_size_kb": rom_size_kb,
        "sram_size_code_hex": f"0x{sram_size_code:02X}",
        "sram_size_kb": sram_size_kb,
        "country_code_hex": f"0x{country_code:02X}",
        "region": COUNTRY_NAMES.get(country_code, f"Unknown (0x{country_code:02X})"),
        "developer_id_hex": f"0x{developer_id:02X}",
        "mask_rom_version": mask_rom_version,
        "revision": f"1.{mask_rom_version} (Rev {mask_rom_version})",
        "expansion_ram_hex": expansion_ram_hex,
        "special_version_hex": special_version_hex,
        "cart_subtype_hex": cart_subtype_hex,
        "header_checksum_hex": f"0x{checksum:04X}",
        "header_complement_hex": f"0x{checksum_complement:04X}",
        "complement_xor_hex": f"0x{(checksum ^ checksum_complement):04X}",
        "computed_checksum_hex": f"0x{computed_checksum:04X}",
        "checksum_valid": (checksum == computed_checksum)
        and ((checksum ^ checksum_complement) == 0xFFFF),
        "vectors": {
            "native_nmi": f"0x{native_nmi:04X}",
            "native_irq": f"0x{native_irq:04X}",
            "emulation_reset": f"0x{emu_reset:04X}",
            "emulation_irq_brk": f"0x{emu_irq_brk:04X}",
        },
    }


def has_smc_copier_header(raw_len: int) -> bool:
    """Detect a 512-byte copier header on a 32 KiB bank-aligned SNES ROM image."""
    return (
        raw_len > COPIER_HEADER_BYTES
        and (raw_len - COPIER_HEADER_BYTES) % SNES_BANK_ALIGNMENT == 0
    )


def _inspect_rom_with_bytes(
    path: Path,
    *,
    max_size_bytes: int | None = None,
) -> tuple[dict[str, object], bytes]:
    report = _empty_report(path)
    limit = MAX_ROM_SIZE_BYTES if max_size_bytes is None else max_size_bytes

    if not path.exists():
        raise RomToolError(EXIT_INPUT_ERROR, "file_not_found", f"ROM file not found: {path}")
    if not path.is_file():
        raise RomToolError(EXIT_INPUT_ERROR, "not_a_file", f"Path is not a regular file: {path}")

    try:
        file_size = path.stat().st_size
    except OSError as exc:
        raise RomToolError(EXIT_INPUT_ERROR, "read_error", f"Failed to stat ROM file: {exc}") from exc

    if file_size > limit:
        raise RomToolError(
            EXIT_INPUT_ERROR,
            "file_too_large",
            f"File size ({file_size} bytes) exceeds maximum allowed ({limit} bytes).",
        )

    try:
        raw = path.read_bytes()
    except OSError as exc:
        raise RomToolError(EXIT_INPUT_ERROR, "read_error", f"Failed to read ROM file: {exc}") from exc

    raw_len = len(raw)
    copier = has_smc_copier_header(raw_len)
    normalized = raw[COPIER_HEADER_BYTES:] if copier else raw

    raw_sha256 = hashlib.sha256(raw).hexdigest()
    norm_sha256 = hashlib.sha256(normalized).hexdigest()
    # SHA-1, MD5, and CRC32 are computed solely for legacy No-Intro ROM identification.
    norm_sha1 = hashlib.sha1(normalized, usedforsecurity=False).hexdigest()
    norm_md5 = hashlib.md5(normalized, usedforsecurity=False).hexdigest()
    norm_crc32 = f"{zlib.crc32(normalized) & 0xFFFFFFFF:08x}"

    report.update(
        {
            "raw_size_bytes": raw_len,
            "has_copier_header": copier,
            "copier_header_bytes": COPIER_HEADER_BYTES if copier else 0,
            "normalized_size_bytes": len(normalized),
            "raw_sha256": raw_sha256,
            "hashes_headerless": {
                "sha256": norm_sha256,
                "sha1": norm_sha1,
                "md5": norm_md5,
                "crc32": norm_crc32,
            },
        }
    )

    try:
        snes_header = parse_hirom_header(normalized)
    except ValueError as exc:
        report["status"] = "error"
        report["error_code"] = "rom_too_small"
        report["error"] = str(exc)
        return report, normalized

    matches_usa_clean = (
        len(normalized) == EXPECTED_SIZE_BYTES
        and norm_sha256 == EXPECTED_USA_SHA256
        and norm_sha1 == EXPECTED_USA_SHA1
        and norm_md5 == EXPECTED_USA_MD5
        and norm_crc32 == EXPECTED_USA_CRC32
    )

    report["snes_header"] = snes_header
    report["matches_expected_usa_rom"] = matches_usa_clean
    report["ok"] = matches_usa_clean
    report["status"] = "ok" if matches_usa_clean else "mismatch"
    return report, normalized


def inspect_rom(path: Path, *, max_size_bytes: int | None = None) -> dict[str, object]:
    """Inspect a local ROM file and return the consistent JSON-serializable report."""
    report, _ = _inspect_rom_with_bytes(path, max_size_bytes=max_size_bytes)
    return report


def _has_git_ancestor(directory: Path) -> bool:
    cur = directory
    while True:
        if (cur / ".git").exists():
            return True
        if cur.parent == cur:
            return False
        cur = cur.parent


def _existing_ancestor(path: Path) -> Path:
    cur = path
    while not cur.exists():
        if cur.parent == cur:
            return cur
        cur = cur.parent
    return cur


def _ensure_gitignored_if_in_repo(out_resolved: Path) -> None:
    """Fail closed if out_resolved lies inside a Git worktree and is not git-ignored."""
    probe = _existing_ancestor(out_resolved.parent)
    if probe.is_file():
        probe = probe.parent

    try:
        top = subprocess.run(
            ["git", "rev-parse", "--show-toplevel"],
            cwd=str(probe),
            text=True,
            capture_output=True,
            check=False,
        )
    except OSError as exc:
        if _has_git_ancestor(probe):
            raise RomToolError(
                EXIT_OUTPUT_ERROR,
                "output_not_gitignored",
                f"Cannot verify .gitignore status because git failed ({exc}); "
                "refusing to write inside a Git repository.",
            ) from exc
        return

    if top.returncode != 0:
        # Handle writing directly inside a .git directory (rev-parse --show-toplevel fails there).
        if _has_git_ancestor(probe) or ".git" in out_resolved.parts:
            in_git = subprocess.run(
                ["git", "rev-parse", "--is-inside-git-dir"],
                cwd=str(probe),
                text=True,
                capture_output=True,
                check=False,
            )
            if in_git.returncode == 0 and in_git.stdout.strip() == "true":
                raise RomToolError(
                    EXIT_OUTPUT_ERROR,
                    "output_not_gitignored",
                    "Refusing to emit normalized ROM inside a .git directory.",
                )
        return

    repo_root = Path(top.stdout.strip()).resolve()
    try:
        rel = out_resolved.relative_to(repo_root).as_posix()
    except ValueError:
        return

    if rel == ".git" or rel.startswith(".git/"):
        raise RomToolError(
            EXIT_OUTPUT_ERROR,
            "output_not_gitignored",
            "Refusing to emit normalized ROM inside a .git directory.",
        )

    chk = subprocess.run(
        ["git", "-c", "core.ignorecase=false", "check-ignore", "-q", "--no-index", "--", rel],
        cwd=str(repo_root),
        capture_output=True,
        check=False,
    )
    if chk.returncode == 0:
        return
    if chk.returncode == 1:
        raise RomToolError(
            EXIT_OUTPUT_ERROR,
            "output_not_gitignored",
            f"Refusing to emit normalized ROM to non-gitignored path inside repository: {rel}",
        )
    err = chk.stderr.decode("utf-8", errors="replace").strip()
    raise RomToolError(
        EXIT_OUTPUT_ERROR,
        "output_not_gitignored",
        f"Failed to verify .gitignore status for '{rel}': {err}",
    )


def _validate_emit_target(rom_path: Path, out_path: Path, *, force: bool) -> Path:
    try:
        rom_resolved = rom_path.resolve()
        out_resolved = out_path.resolve()
    except OSError as exc:
        raise RomToolError(EXIT_OUTPUT_ERROR, "write_error", f"Invalid output path: {exc}") from exc

    if out_resolved == rom_resolved:
        raise RomToolError(
            EXIT_OUTPUT_ERROR,
            "output_same_as_input",
            "Refusing to overwrite the original ROM file.",
        )

    if out_path.exists():
        try:
            if rom_path.exists() and os.path.samefile(rom_path, out_path):
                raise RomToolError(
                    EXIT_OUTPUT_ERROR,
                    "output_same_as_input",
                    "Refusing to overwrite the original ROM file.",
                )
        except OSError:
            pass
        if out_path.is_dir():
            raise RomToolError(
                EXIT_OUTPUT_ERROR,
                "output_is_directory",
                f"Output path is a directory: {out_path}",
            )
        if not force:
            raise RomToolError(
                EXIT_OUTPUT_ERROR,
                "output_exists",
                f"Output file already exists: {out_path} (pass --force to overwrite).",
            )

    _ensure_gitignored_if_in_repo(out_resolved)
    return out_resolved


def _write_atomic(out_resolved: Path, payload: bytes, *, force: bool) -> None:
    try:
        out_resolved.parent.mkdir(parents=True, exist_ok=True)
    except OSError as exc:
        raise RomToolError(
            EXIT_OUTPUT_ERROR,
            "write_error",
            f"Failed to create output directory: {exc}",
        ) from exc

    if not force:
        try:
            fd = os.open(
                str(out_resolved),
                os.O_WRONLY | os.O_CREAT | os.O_EXCL | getattr(os, "O_BINARY", 0),
                0o600,
            )
        except FileExistsError as exc:
            raise RomToolError(
                EXIT_OUTPUT_ERROR,
                "output_exists",
                f"Output file already exists: {out_resolved} (pass --force to overwrite).",
            ) from exc
        except OSError as exc:
            raise RomToolError(
                EXIT_OUTPUT_ERROR,
                "write_error",
                f"Failed to create output file: {exc}",
            ) from exc
        try:
            with os.fdopen(fd, "wb") as fh:
                fh.write(payload)
        except OSError as exc:
            try:
                out_resolved.unlink(missing_ok=True)
            except OSError:
                pass
            raise RomToolError(
                EXIT_OUTPUT_ERROR,
                "write_error",
                f"Failed to write output file: {exc}",
            ) from exc
        return

    tmp_name: str | None = None
    try:
        with tempfile.NamedTemporaryFile(
            dir=str(out_resolved.parent),
            prefix=".verify_rom_",
            suffix=".tmp",
            delete=False,
        ) as tmp_fh:
            tmp_name = tmp_fh.name
            tmp_fh.write(payload)
        os.replace(tmp_name, out_resolved)
        tmp_name = None
    except OSError as exc:
        raise RomToolError(
            EXIT_OUTPUT_ERROR,
            "write_error",
            f"Failed to write output file: {exc}",
        ) from exc
    finally:
        if tmp_name is not None:
            try:
                os.unlink(tmp_name)
            except OSError:
                pass


def _print_text_report(report: dict[str, object]) -> None:
    hdr = report["snes_header"]
    hashes = report["hashes_headerless"]
    assert isinstance(hdr, dict) and isinstance(hashes, dict)

    game_code = hdr["game_code"] if hdr["has_extended_header"] else None
    maker_code = hdr["maker_code"] if hdr["has_extended_header"] else None
    rom_size_str = f"{hdr['rom_size_kb']} KiB" if hdr["rom_size_kb"] is not None else "unknown"
    sram_size_str = f"{hdr['sram_size_kb']} KiB" if hdr["sram_size_kb"] is not None else "unknown"

    print(f"File:             {report['file_name']} ({report['raw_size_bytes']:,} bytes)")
    print(
        f"Copier Header:    "
        f"{'YES (512 bytes)' if report['has_copier_header'] else 'NO (0 bytes, unheadered)'}"
    )
    print(f"Title:            '{hdr['title']}'")
    print(
        f"Game / Maker:     {game_code if game_code else 'N/A'} / "
        f"{maker_code if maker_code else 'N/A'} "
        f"(extended header={'YES' if hdr['has_extended_header'] else 'NO'})"
    )
    print(f"Mapping / Speed:  {hdr['mapping']} ({hdr['map_mode_hex']}), FastROM={hdr['fastrom']}")
    print(f"Cartridge Type:   {hdr['rom_type_desc']} | ROM={rom_size_str} | SRAM={sram_size_str}")
    print(f"Region / Rev:     {hdr['region']} | {hdr['revision']}")
    print(
        f"SNES Checksum:    {hdr['header_checksum_hex']} "
        f"(computed {hdr['computed_checksum_hex']}, "
        f"complement {hdr['header_complement_hex']}, valid={hdr['checksum_valid']})"
    )
    print(f"SHA-256:          {hashes['sha256']}")
    print(f"SHA-1:            {hashes['sha1']}")
    print(f"MD5:              {hashes['md5']}")
    print(f"CRC32:            {hashes['crc32']}")
    print(f"Matches Expected: {'PASS' if report['matches_expected_usa_rom'] else 'FAIL'}")
    if report["emitted_normalized_copy"] is not None:
        print(f"Normalized Copy:  {report['emitted_normalized_copy']}")
    if report["error"] is not None:
        print(f"Note:             {report['error']}", file=sys.stderr)


def _emit_error(report: dict[str, object], as_json: bool) -> None:
    if as_json:
        print(json.dumps(report, indent=2))
    else:
        print(f"ERROR [{report['error_code']}]: {report['error']}", file=sys.stderr)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Read-only EarthBound (USA) ROM verifier.",
        epilog=(
            "Exit codes: 0=match, 1=mismatch, 2=usage error, "
            "3=input error, 4=invalid format, 5=output error."
        ),
    )
    parser.add_argument(
        "rom",
        nargs="?",
        default="EarthBound (USA).sfc",
        help="Path to the local EarthBound ROM image (default: 'EarthBound (USA).sfc')",
    )
    parser.add_argument(
        "--emit-normalized",
        type=Path,
        default=None,
        help="Optional git-ignored output path for a verified headerless copy (never alters source).",
    )
    parser.add_argument(
        "--force",
        action="store_true",
        help="Allow --emit-normalized to overwrite an existing destination (never the source ROM).",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        help="Output machine-readable JSON with a consistent schema (including on errors).",
    )
    args = parser.parse_args(argv)

    rom_path = Path(args.rom)
    report = _empty_report(rom_path)

    try:
        report, normalized = _inspect_rom_with_bytes(rom_path)
    except RomToolError as exc:
        report["status"] = "error"
        report["ok"] = False
        report["error_code"] = exc.error_code
        report["error"] = exc.message
        _emit_error(report, args.json)
        return exc.exit_code

    if report["status"] == "error":
        _emit_error(report, args.json)
        return EXIT_INVALID_FORMAT

    if args.emit_normalized is not None:
        try:
            out_resolved = _validate_emit_target(rom_path, args.emit_normalized, force=args.force)
        except RomToolError as exc:
            report["status"] = "error"
            report["ok"] = False
            report["error_code"] = exc.error_code
            report["error"] = exc.message
            _emit_error(report, args.json)
            return exc.exit_code

        if not report["matches_expected_usa_rom"]:
            report["error_code"] = "emit_refused_mismatch"
            report["error"] = (
                "Normalized copy was not emitted because the ROM did not match "
                "expected EarthBound (USA) verification."
            )
        else:
            try:
                _write_atomic(out_resolved, normalized, force=args.force)
            except RomToolError as exc:
                report["status"] = "error"
                report["ok"] = False
                report["error_code"] = exc.error_code
                report["error"] = exc.message
                _emit_error(report, args.json)
                return exc.exit_code
            report["emitted_normalized_copy"] = str(out_resolved)

    if args.json:
        print(json.dumps(report, indent=2))
    else:
        _print_text_report(report)

    return EXIT_OK if report["matches_expected_usa_rom"] else EXIT_MISMATCH


if __name__ == "__main__":
    raise SystemExit(main())
