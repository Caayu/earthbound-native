#!/usr/bin/env python3
"""
EarthBound Native — Pre-Commit, Staged & Tracked Content Guard

Inspects staged Git index blobs (or explicit files) and fails closed if any
proprietary asset, ROM, patch, save file, extracted dump, archive, unexpected
binary, secret, oversized blob, forbidden directory, unapproved gitlink/symlink,
or CRLF shell hook is staged.

Uses only the Python standard library for full reproducibility.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import struct
import subprocess
import sys
from pathlib import Path, PurePosixPath
from typing import Iterable

EXIT_OK = 0
EXIT_VIOLATION = 1
EXIT_ERROR = 2

DEFAULT_MAX_FILE_BYTES = 262_144  # 256 KiB
STREAM_HASH_MAX_BYTES = 16 * 1024 * 1024 + 512  # 16 MiB + 512-byte copier header
COPIER_HEADER_BYTES = 512
SNES_BANK_ALIGNMENT = 0x8000

KNOWN_ROM_SHA256: dict[str, str] = {
    "a8fe2226728002786d68c27ddddf0b90a894db52e4dfe268fdf72a68cae5f02e": (
        "EarthBound (USA) (headerless)"
    ),
}

# Explicit allowlist for future original/licensed binary test fixtures (via ADR).
ALLOWLISTED_BINARY_PATHS: frozenset[str] = frozenset()

FORBIDDEN_EXTENSIONS: frozenset[str] = frozenset(
    {
        # SNES / copier ROM images & patches
        ".sfc",
        ".smc",
        ".fig",
        ".swc",
        ".sfr",
        ".mgd",
        ".gd3",
        ".gd7",
        ".dx2",
        ".ufo",
        ".048",
        ".058",
        ".078",
        ".bs",
        ".st",
        ".rom",
        ".hirom",
        ".lorom",
        ".ips",
        ".bps",
        ".ups",
        ".xdelta",
        ".vcdiff",
        ".ppf",
        ".ebp",
        # Save RAM, save states, emulator movies & dumps
        ".srm",
        ".sram",
        ".sav",
        ".nv",
        ".rtc",
        ".sta",
        ".zst",
        ".mss",
        ".bst",
        ".bsz",
        ".smv",
        ".lsmv",
        ".bk2",
        ".r08",
        ".dmp",
        ".dump",
        ".ram",
        ".wram",
        ".aram",
        ".vram",
        ".cgram",
        ".oam",
        # Extracted SNES / EarthBound audio & graphics blobs
        ".spc",
        ".brr",
        ".rsn",
        ".pcm",
        ".msu",
        ".vgm",
        ".vgz",
        ".ebm",
        ".ebf",
        ".chr",
        ".pal",
        ".tpl",
        ".2bpp",
        ".4bpp",
        ".8bpp",
        ".bpp",
        ".tilemap",
        ".nam",
        ".col",
        # Generic binary blobs & archives
        ".bin",
        ".dat",
        ".raw",
        ".pak",
        ".img",
        ".iso",
        ".zip",
        ".7z",
        ".rar",
        ".tar",
        ".tgz",
        ".gz",
        ".bz2",
        ".xz",
        # Media files (require explicit ADR allowlist before tracking)
        ".wav",
        ".mp3",
        ".ogg",
        ".flac",
        ".png",
        ".bmp",
        ".tga",
        ".dds",
        ".jpg",
        ".jpeg",
        ".gif",
        ".webp",
        # Compiled binaries, libraries, packages & debug symbols
        ".exe",
        ".dll",
        ".pdb",
        ".ilk",
        ".iobj",
        ".ipdb",
        ".idb",
        ".tlog",
        ".obj",
        ".o",
        ".a",
        ".lib",
        ".so",
        ".dylib",
        ".exp",
        ".wasm",
        ".elf",
        ".out",
        ".app",
        ".msi",
        ".msix",
        ".dmg",
        ".pkg",
        ".deb",
        ".rpm",
        ".appimage",
        # Secrets, bytecode, logs & temp files
        ".pem",
        ".key",
        ".p12",
        ".pfx",
        ".secret",
        ".pyc",
        ".pyo",
        ".pyd",
        ".log",
        ".tmp",
        ".temp",
        ".bak",
        ".orig",
        ".swp",
        ".swo",
        ".lnk",
    }
)

FORBIDDEN_NAME_PATTERNS: tuple[tuple[re.Pattern[str], str], ...] = (
    (re.compile(r"\.state[^/]*$"), "emulator save-state filename"),
    (re.compile(r"\.st[0-9]+$"), "numbered save-state extension"),
    (re.compile(r"\.zs[0-9]$"), "ZSNES save-state extension"),
    (re.compile(r"\.z[0-9]{2}$"), "ZSNES numbered save-state extension"),
    (re.compile(r"\.fc[0-9]$"), "numbered emulator save-state extension"),
    (re.compile(r"\.00[0-9]$"), "numbered save-state extension"),
    (re.compile(r"\.so\.[0-9.]+$"), "versioned shared library"),
    (re.compile(r"^\.env(?:\..+)?$"), "local environment file"),
    (re.compile(r"^(?:eh)?thumbs\.db$"), "Windows thumbnail cache"),
    (re.compile(r"^desktop\.ini$"), "Windows desktop metadata"),
    (re.compile(r"^\.ds_store$"), "macOS directory metadata"),
    (re.compile(r"^\._"), "macOS AppleDouble metadata"),
    (re.compile(r"^id_(?:rsa|dsa|ecdsa|ed25519)$"), "private SSH key"),
)

FORBIDDEN_DIRS: frozenset[str] = frozenset(
    {
        "roms",
        "rom",
        "extracted",
        "assets_extracted",
        "extracted_assets",
        "proprietary",
        "private",
        "saves",
        "savestates",
        "save_states",
        "dumps",
        "candidates",
        "external",
        "vendor",
        "third_party_builds",
        "downloads",
        "tmp",
        "temp",
        "local",
        "build",
        "out",
        "dist",
        "bin",
        "obj",
        "target",
        "cmakefiles",
        ".cache",
        "__pycache__",
        ".venv",
        "venv",
        "env",
        ".pytest_cache",
        ".mypy_cache",
        ".ruff_cache",
        ".tox",
        ".nox",
        "htmlcov",
        "node_modules",
        ".vs",
        ".vscode",
        ".idea",
    }
)

FORBIDDEN_DIR_PAIRS: frozenset[tuple[str, str]] = frozenset(
    {
        ("poc", "run"),
        ("poc", "assets"),
        ("poc", "extracted"),
    }
)


def _has_binary_nul(data: bytes, sample_size: int = 8192) -> bool:
    return b"\x00" in data[:sample_size]


def _is_printable_ascii_prefix(data: bytes, length: int = 16) -> bool:
    sample = data[:length]
    return all(b in (9, 10, 13) or 0x20 <= b <= 0x7E for b in sample)


def detect_magic_signature(data: bytes) -> str | None:
    """Return a description if bytes match a forbidden binary/archive/patch signature."""
    if not data:
        return None
    if data.startswith(b"SNES-SPC700 Sound File Data"):
        return "SNES SPC700 audio dump signature"
    if data.startswith(b"PATCH") and (
        _has_binary_nul(data) or not _is_printable_ascii_prefix(data, 16) or data.endswith(b"EOF")
    ):
        return "IPS patch signature"
    if data.startswith(b"BPS1") and (_has_binary_nul(data) or not _is_printable_ascii_prefix(data)):
        return "BPS patch signature"
    if data.startswith(b"UPS1") and (_has_binary_nul(data) or not _is_printable_ascii_prefix(data)):
        return "UPS patch signature"
    if data.startswith(b"\xd6\xc3\xc4"):
        return "VCDIFF/xdelta patch signature"
    if data.startswith(b"PK\x03\x04"):
        return "ZIP archive signature"
    if data.startswith(b"7z\xbc\xaf\x27\x1c"):
        return "7-Zip archive signature"
    if data.startswith(b"Rar!\x1a\x07"):
        return "RAR archive signature"
    if data.startswith(b"\x1f\x8b"):
        return "gzip archive signature"
    if data.startswith(b"BZh") and len(data) >= 10 and data[4:10] == b"1AY&SY":
        return "bzip2 archive signature"
    if data.startswith(b"\xfd7zXZ\x00"):
        return "XZ archive signature"
    if data.startswith(b"\x7fELF"):
        return "ELF executable signature"
    if data.startswith(
        (b"\xfe\xed\xfa\xce", b"\xce\xfa\xed\xfe", b"\xfe\xed\xfa\xcf", b"\xcf\xfa\xed\xfe")
    ):
        return "Mach-O executable signature"
    if data.startswith(b"\x00asm"):
        return "WebAssembly binary signature"
    if data.startswith(b"MZ") and (b"\x00" in data[:128] or b"PE\x00\x00" in data[:4096]):
        return "Windows PE executable/DLL signature"
    if data.startswith(b"\x89PNG\r\n\x1a\n"):
        return "PNG image signature"
    if data.startswith(b"\xff\xd8\xff"):
        return "JPEG image signature"
    if len(data) >= 12 and data[:4] == b"RIFF" and data[8:12] == b"WAVE":
        return "WAVE audio signature"
    if data.startswith(b"OggS"):
        return "Ogg media signature"
    if data.startswith(b"fLaC"):
        return "FLAC audio signature"
    if data.startswith(b"S-MSU1"):
        return "MSU-1 data signature"
    return None


def looks_like_snes_rom(data: bytes) -> bool:
    """Detect a valid LoROM or HiROM internal SNES header (with or without 512B copier header)."""
    for copier_offset in (0, COPIER_HEADER_BYTES):
        if len(data) <= copier_offset:
            continue
        payload = data[copier_offset:]
        for hdr_base in (0x7FC0, 0xFFC0):
            if len(payload) < hdr_base + 0x40:
                continue
            map_mode = payload[hdr_base + 0x15]
            rom_type = payload[hdr_base + 0x16]
            comp, csum = struct.unpack_from("<HH", payload, hdr_base + 0x1C)
            if (csum ^ comp) != 0xFFFF:
                continue
            if (map_mode & 0x20) == 0 or rom_type > 0x06:
                continue
            title = payload[hdr_base : hdr_base + 0x15]
            if all(0x20 <= b <= 0x7E for b in title):
                return True
    return False


def _violation(path: str, rule: str, detail: str) -> dict[str, str]:
    return {"path": path, "rule": rule, "detail": detail}


def check_path_policy(rel_path: str) -> list[dict[str, str]]:
    """Validate a repository-relative POSIX path against directory, name, and extension rules."""
    violations: list[dict[str, str]] = []
    posix = PurePosixPath(rel_path)
    parts_lower = [part.lower() for part in posix.parts]
    dir_parts = parts_lower[:-1]
    name_lower = posix.name.lower()

    for seg in dir_parts:
        if (
            seg in FORBIDDEN_DIRS
            or seg.startswith("build-")
            or seg.startswith("cmake-build-")
            or seg.endswith(".dsym")
            or seg.endswith(".egg-info")
        ):
            violations.append(
                _violation(rel_path, "forbidden_directory", f"inside forbidden directory '{seg}/'")
            )
            break
    else:
        for idx in range(len(dir_parts) - 1):
            pair = (dir_parts[idx], dir_parts[idx + 1])
            if pair in FORBIDDEN_DIR_PAIRS:
                violations.append(
                    _violation(
                        rel_path,
                        "forbidden_directory",
                        f"inside forbidden directory '{pair[0]}/{pair[1]}/'",
                    )
                )
                break

    if name_lower != ".env.example":
        for pattern, reason in FORBIDDEN_NAME_PATTERNS:
            if pattern.search(name_lower):
                violations.append(
                    _violation(rel_path, "forbidden_filename", f"matches blocked {reason}")
                )
                break

    ext_lower = posix.suffix.lower()
    if ext_lower in FORBIDDEN_EXTENSIONS:
        violations.append(
            _violation(
                rel_path,
                "forbidden_extension",
                f"blocked extension '{ext_lower}' (case-insensitive)",
            )
        )

    return violations


# Required repository protection files verified in --tracked mode.
REQUIRED_PROTECTION_FILES: tuple[str, ...] = (
    ".gitignore",
    ".gitattributes",
    ".githooks/pre-commit",
    "tools/check_staged.py",
    "tools/install_hooks.py",
)

LF_REQUIRED_EXTENSIONS: frozenset[str] = frozenset(
    {".sh", ".py", ".md", ".json", ".yml", ".yaml"}
)
LF_REQUIRED_NAMES: frozenset[str] = frozenset(
    {".gitignore", ".gitattributes", ".editorconfig", "license"}
)


def _requires_lf(rel_path: str) -> bool:
    posix = PurePosixPath(rel_path)
    if posix.suffix.lower() in LF_REQUIRED_EXTENSIONS:
        return True
    if posix.name.lower() in LF_REQUIRED_NAMES:
        return True
    return len(posix.parts) >= 2 and posix.parts[0] == ".githooks"


def _requires_executable(rel_path: str) -> bool:
    posix = PurePosixPath(rel_path)
    return len(posix.parts) == 2 and posix.parts[0] == ".githooks"


def _check_known_hashes(
    rel_path: str, raw_sha256: str, headerless_sha256: str | None
) -> list[dict[str, str]]:
    violations: list[dict[str, str]] = []
    if raw_sha256 in KNOWN_ROM_SHA256:
        violations.append(
            _violation(
                rel_path,
                "known_rom_hash",
                f"matches known proprietary ROM SHA-256 ({KNOWN_ROM_SHA256[raw_sha256]})",
            )
        )
    elif headerless_sha256 is not None and headerless_sha256 in KNOWN_ROM_SHA256:
        violations.append(
            _violation(
                rel_path,
                "known_rom_hash",
                f"matches known proprietary ROM SHA-256 after 512-byte copier header "
                f"({KNOWN_ROM_SHA256[headerless_sha256]})",
            )
        )
    return violations


def check_content_policy(
    rel_path: str,
    data: bytes,
    max_file_bytes: int = DEFAULT_MAX_FILE_BYTES,
) -> list[dict[str, str]]:
    """Inspect in-memory blob contents (used when size <= max_file_bytes)."""
    violations: list[dict[str, str]] = []
    size = len(data)

    raw_sha = hashlib.sha256(data).hexdigest()
    headerless_sha: str | None = None
    if size > COPIER_HEADER_BYTES and (size - COPIER_HEADER_BYTES) % SNES_BANK_ALIGNMENT == 0:
        headerless_sha = hashlib.sha256(data[COPIER_HEADER_BYTES:]).hexdigest()
    violations.extend(_check_known_hashes(rel_path, raw_sha, headerless_sha))

    if size > max_file_bytes:
        violations.append(
            _violation(
                rel_path,
                "file_too_large",
                f"size {size} bytes exceeds limit of {max_file_bytes} bytes",
            )
        )

    if rel_path not in ALLOWLISTED_BINARY_PATHS:
        magic = detect_magic_signature(data)
        if magic is not None:
            violations.append(_violation(rel_path, "forbidden_magic", f"detected {magic}"))
        if looks_like_snes_rom(data):
            violations.append(
                _violation(
                    rel_path,
                    "snes_header_detected",
                    "contains a valid SNES internal ROM header signature",
                )
            )
        if _has_binary_nul(data):
            violations.append(
                _violation(
                    rel_path,
                    "binary_content",
                    "contains NUL bytes and is not on the allowlist",
                )
            )

    if _requires_lf(rel_path) and b"\r" in data:
        violations.append(
            _violation(
                rel_path,
                "crlf_line_endings",
                "file must use LF line endings per repository policy (found CR byte)",
            )
        )

    return violations


def _run_git(
    repo_root: Path,
    args: list[str],
    *,
    input_bytes: bytes | None = None,
) -> subprocess.CompletedProcess[bytes]:
    return subprocess.run(
        ["git", "-c", "core.quotepath=false", *args],
        cwd=str(repo_root),
        input=input_bytes,
        capture_output=True,
        check=False,
    )


def _resolve_repo_root(start: Path) -> Path:
    proc = _run_git(start, ["rev-parse", "--show-toplevel"])
    if proc.returncode != 0:
        err = proc.stderr.decode("utf-8", errors="replace").strip()
        raise RuntimeError(f"Not a Git repository: {err or start}")
    return Path(proc.stdout.decode("utf-8", errors="replace").strip())


def _list_staged_paths(repo_root: Path) -> list[str]:
    proc = _run_git(repo_root, ["diff", "--cached", "--name-status", "--no-renames", "-z"])
    if proc.returncode != 0:
        err = proc.stderr.decode("utf-8", errors="replace").strip()
        raise RuntimeError(f"Failed to list staged files: {err}")
    tokens = proc.stdout.split(b"\x00")
    paths: list[str] = []
    idx = 0
    while idx + 1 < len(tokens):
        status = tokens[idx].decode("utf-8", errors="replace")
        raw_path = tokens[idx + 1]
        idx += 2
        if not status:
            continue
        if status.startswith("D"):
            continue
        paths.append(raw_path.decode("utf-8", errors="surrogateescape"))
    return paths


def _get_index_entries(repo_root: Path, paths: list[str]) -> dict[str, tuple[str, str]]:
    """Return mapping path -> (mode, oid) from the Git index (highest/stage-0 entry)."""
    if not paths:
        return {}
    proc = _run_git(repo_root, ["ls-files", "--stage", "-z", "--", *paths])
    if proc.returncode != 0:
        err = proc.stderr.decode("utf-8", errors="replace").strip()
        raise RuntimeError(f"Failed to inspect Git index: {err}")
    entries: dict[str, tuple[str, str]] = {}
    for record in proc.stdout.split(b"\x00"):
        if not record:
            continue
        meta, sep, raw_path = record.partition(b"\t")
        if not sep:
            continue
        parts = meta.decode("ascii", errors="replace").split()
        if len(parts) < 3:
            continue
        mode, oid = parts[0], parts[1]
        rel_path = raw_path.decode("utf-8", errors="surrogateescape")
        entries[rel_path] = (mode, oid)
    return entries


def _get_gitignored_paths(repo_root: Path, paths: list[str]) -> set[str]:
    """Return staged paths matched by .gitignore (case-sensitive check for portability)."""
    if not paths:
        return set()
    payload = b"\x00".join(p.encode("utf-8", errors="surrogateescape") for p in paths) + b"\x00"
    proc = _run_git(
        repo_root,
        ["-c", "core.ignorecase=false", "check-ignore", "--no-index", "--stdin", "-z"],
        input_bytes=payload,
    )
    if proc.returncode not in (0, 1):
        err = proc.stderr.decode("utf-8", errors="replace").strip()
        raise RuntimeError(f"git check-ignore failed (exit {proc.returncode}): {err}")
    if proc.returncode == 1:
        return set()
    return {
        raw.decode("utf-8", errors="surrogateescape")
        for raw in proc.stdout.split(b"\x00")
        if raw
    }


def _get_blob_size(repo_root: Path, oid: str) -> int:
    proc = _run_git(repo_root, ["cat-file", "-s", oid])
    if proc.returncode != 0:
        err = proc.stderr.decode("utf-8", errors="replace").strip()
        raise RuntimeError(f"git cat-file -s failed for {oid}: {err}")
    return int(proc.stdout.decode("ascii").strip())


def _read_blob(repo_root: Path, oid: str) -> bytes:
    proc = _run_git(repo_root, ["cat-file", "blob", oid])
    if proc.returncode != 0:
        err = proc.stderr.decode("utf-8", errors="replace").strip()
        raise RuntimeError(f"git cat-file blob failed for {oid}: {err}")
    return proc.stdout


def _stream_hash_blob(repo_root: Path, oid: str, size: int) -> tuple[str, str | None]:
    want_headerless = (
        size > COPIER_HEADER_BYTES and (size - COPIER_HEADER_BYTES) % SNES_BANK_ALIGNMENT == 0
    )
    raw_hasher = hashlib.sha256()
    hdr_hasher = hashlib.sha256() if want_headerless else None
    seen = 0

    proc = subprocess.Popen(
        ["git", "cat-file", "blob", oid],
        cwd=str(repo_root),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    assert proc.stdout is not None and proc.stderr is not None
    try:
        while True:
            chunk = proc.stdout.read(65536)
            if not chunk:
                break
            raw_hasher.update(chunk)
            if hdr_hasher is not None:
                if seen >= COPIER_HEADER_BYTES:
                    hdr_hasher.update(chunk)
                elif seen + len(chunk) > COPIER_HEADER_BYTES:
                    hdr_hasher.update(chunk[COPIER_HEADER_BYTES - seen :])
            seen += len(chunk)
        stderr = proc.stderr.read()
        rc = proc.wait()
    finally:
        proc.stdout.close()
        proc.stderr.close()

    if rc != 0:
        raise RuntimeError(f"git cat-file stream failed for {oid}: {stderr.decode('utf-8', 'replace').strip()}")
    return raw_hasher.hexdigest(), (hdr_hasher.hexdigest() if hdr_hasher is not None else None)


def _stream_hash_file(path: Path, size: int) -> tuple[str, str | None]:
    want_headerless = (
        size > COPIER_HEADER_BYTES and (size - COPIER_HEADER_BYTES) % SNES_BANK_ALIGNMENT == 0
    )
    raw_hasher = hashlib.sha256()
    hdr_hasher = hashlib.sha256() if want_headerless else None
    seen = 0
    with path.open("rb") as fh:
        while True:
            chunk = fh.read(65536)
            if not chunk:
                break
            raw_hasher.update(chunk)
            if hdr_hasher is not None:
                if seen >= COPIER_HEADER_BYTES:
                    hdr_hasher.update(chunk)
                elif seen + len(chunk) > COPIER_HEADER_BYTES:
                    hdr_hasher.update(chunk[COPIER_HEADER_BYTES - seen :])
            seen += len(chunk)
    return raw_hasher.hexdigest(), (hdr_hasher.hexdigest() if hdr_hasher is not None else None)


def _list_tracked_entries(repo_root: Path) -> dict[str, tuple[str, str]]:
    """Return mapping path -> (mode, oid) for every tracked entry in the Git index."""
    proc = _run_git(repo_root, ["ls-files", "--stage", "-z"])
    if proc.returncode != 0:
        err = proc.stderr.decode("utf-8", errors="replace").strip()
        raise RuntimeError(f"Failed to list tracked files: {err}")
    entries: dict[str, tuple[str, str]] = {}
    for record in proc.stdout.split(b"\x00"):
        if not record:
            continue
        meta, sep, raw_path = record.partition(b"\t")
        if not sep:
            continue
        parts = meta.decode("ascii", errors="replace").split()
        if len(parts) < 3:
            continue
        mode, oid = parts[0], parts[1]
        rel_path = raw_path.decode("utf-8", errors="surrogateescape")
        entries[rel_path] = (mode, oid)
    return entries


def _inspect_index_entries(
    resolved_root: Path,
    paths: list[str],
    entries: dict[str, tuple[str, str]],
    *,
    mode_label: str,
    max_file_bytes: int,
    check_gitignore: bool,
) -> dict[str, object]:
    ignored = _get_gitignored_paths(resolved_root, paths) if check_gitignore else set()
    ignored_rule = "gitignored_file_tracked" if mode_label == "tracked" else "gitignored_file_staged"

    violations: list[dict[str, str]] = []
    for rel_path in paths:
        violations.extend(check_path_policy(rel_path))
        if rel_path in ignored:
            violations.append(
                _violation(
                    rel_path,
                    ignored_rule,
                    "path matches .gitignore (likely added with 'git add -f')",
                )
            )
        entry = entries.get(rel_path)
        if entry is None:
            violations.append(
                _violation(rel_path, "missing_index_entry", "could not inspect Git index entry")
            )
            continue
        mode, oid = entry
        if mode == "160000":
            violations.append(
                _violation(
                    rel_path,
                    "unapproved_submodule",
                    "gitlink/submodule entries are blocked by default policy",
                )
            )
            continue
        if mode == "120000":
            violations.append(
                _violation(
                    rel_path,
                    "symlink_blocked",
                    "symbolic links are blocked to prevent escaping repository boundaries",
                )
            )
            continue
        if _requires_executable(rel_path) and mode != "100755":
            violations.append(
                _violation(
                    rel_path,
                    "hook_not_executable",
                    f"hook has mode {mode}; expected 100755 "
                    f"(run 'git update-index --chmod=+x {rel_path}')",
                )
            )

        size = _get_blob_size(resolved_root, oid)
        if size > max_file_bytes:
            violations.append(
                _violation(
                    rel_path,
                    "file_too_large",
                    f"size {size} bytes exceeds limit of {max_file_bytes} bytes",
                )
            )
            if size <= STREAM_HASH_MAX_BYTES:
                raw_sha, hdr_sha = _stream_hash_blob(resolved_root, oid, size)
                violations.extend(_check_known_hashes(rel_path, raw_sha, hdr_sha))
            continue

        blob = _read_blob(resolved_root, oid)
        violations.extend(check_content_policy(rel_path, blob, max_file_bytes=max_file_bytes))

    return {
        "schema_version": 1,
        "mode": mode_label,
        "ok": len(violations) == 0,
        "checked_count": len(paths),
        "violation_count": len(violations),
        "violations": violations,
        "error": None,
    }


def inspect_staged(
    repo_root: Path,
    *,
    max_file_bytes: int = DEFAULT_MAX_FILE_BYTES,
    check_gitignore: bool = True,
) -> dict[str, object]:
    """Inspect all staged (non-deleted) entries in the Git repository at repo_root."""
    resolved_root = _resolve_repo_root(repo_root)
    paths = _list_staged_paths(resolved_root)
    entries = _get_index_entries(resolved_root, paths)
    return _inspect_index_entries(
        resolved_root,
        paths,
        entries,
        mode_label="staged",
        max_file_bytes=max_file_bytes,
        check_gitignore=check_gitignore,
    )


def inspect_tracked(
    repo_root: Path,
    *,
    max_file_bytes: int = DEFAULT_MAX_FILE_BYTES,
    check_gitignore: bool = True,
    check_required_files: bool = True,
) -> dict[str, object]:
    """Inspect all tracked entries in the Git index at repo_root (for CI/full audits)."""
    resolved_root = _resolve_repo_root(repo_root)
    entries = _list_tracked_entries(resolved_root)
    paths = sorted(entries)
    report = _inspect_index_entries(
        resolved_root,
        paths,
        entries,
        mode_label="tracked",
        max_file_bytes=max_file_bytes,
        check_gitignore=check_gitignore,
    )
    if check_required_files:
        violations = report["violations"]
        assert isinstance(violations, list)
        for req in REQUIRED_PROTECTION_FILES:
            if req not in entries:
                violations.append(
                    _violation(
                        req,
                        "missing_protection_file",
                        "required repository protection file is missing from the Git index",
                    )
                )
        report["violation_count"] = len(violations)
        report["ok"] = len(violations) == 0
    return report


def inspect_files(
    file_paths: Iterable[Path],
    *,
    base_dir: Path | None = None,
    max_file_bytes: int = DEFAULT_MAX_FILE_BYTES,
) -> dict[str, object]:
    """Inspect explicit filesystem paths against path and content policies."""
    violations: list[dict[str, str]] = []
    checked = 0
    base = base_dir.resolve() if base_dir is not None else None

    for raw_path in file_paths:
        checked += 1
        if base is not None:
            try:
                rel = raw_path.resolve().relative_to(base).as_posix()
            except ValueError:
                rel = raw_path.name if raw_path.is_absolute() else raw_path.as_posix()
        else:
            rel = raw_path.name if raw_path.is_absolute() else raw_path.as_posix()

        violations.extend(check_path_policy(rel))
        if raw_path.is_symlink():
            violations.append(
                _violation(rel, "symlink_blocked", "symbolic links are blocked by policy")
            )
            continue
        if not raw_path.is_file():
            violations.append(_violation(rel, "not_a_file", "path does not exist or is not a file"))
            continue

        size = raw_path.stat().st_size
        if size > max_file_bytes:
            violations.append(
                _violation(
                    rel,
                    "file_too_large",
                    f"size {size} bytes exceeds limit of {max_file_bytes} bytes",
                )
            )
            if size <= STREAM_HASH_MAX_BYTES:
                raw_sha, hdr_sha = _stream_hash_file(raw_path, size)
                violations.extend(_check_known_hashes(rel, raw_sha, hdr_sha))
            continue

        data = raw_path.read_bytes()
        violations.extend(check_content_policy(rel, data, max_file_bytes=max_file_bytes))

    return {
        "schema_version": 1,
        "mode": "files",
        "ok": len(violations) == 0,
        "checked_count": checked,
        "violation_count": len(violations),
        "violations": violations,
        "error": None,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Block proprietary assets, binaries, secrets, and unsafe files before commit."
    )
    mode_group = parser.add_mutually_exclusive_group()
    mode_group.add_argument(
        "--staged",
        action="store_true",
        help="Inspect staged Git index entries (default when --tracked/--files are omitted).",
    )
    mode_group.add_argument(
        "--tracked",
        action="store_true",
        help="Inspect all tracked Git index entries (plus required protection files and hook modes).",
    )
    mode_group.add_argument(
        "--files",
        nargs="+",
        type=Path,
        default=None,
        help="Inspect explicit file paths instead of the Git index.",
    )
    parser.add_argument(
        "--repo-root",
        type=Path,
        default=Path.cwd(),
        help="Repository root or working directory (default: current directory).",
    )
    parser.add_argument(
        "--max-file-bytes",
        type=int,
        default=DEFAULT_MAX_FILE_BYTES,
        help=f"Maximum allowed single-file size in bytes (default: {DEFAULT_MAX_FILE_BYTES}).",
    )
    parser.add_argument(
        "--no-gitignore-check",
        action="store_true",
        help="Skip git check-ignore validation on staged/tracked paths.",
    )
    parser.add_argument(
        "--no-required-files",
        action="store_true",
        help="In --tracked mode, skip verifying that core repository protection files are tracked.",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        help="Emit machine-readable JSON output.",
    )
    args = parser.parse_args(argv)

    if args.max_file_bytes <= 0:
        parser.error("--max-file-bytes must be a positive integer.")

    mode_name = "files" if args.files is not None else ("tracked" if args.tracked else "staged")
    try:
        if args.files is not None:
            report = inspect_files(
                args.files,
                base_dir=args.repo_root,
                max_file_bytes=args.max_file_bytes,
            )
        elif args.tracked:
            report = inspect_tracked(
                args.repo_root,
                max_file_bytes=args.max_file_bytes,
                check_gitignore=not args.no_gitignore_check,
                check_required_files=not args.no_required_files,
            )
        else:
            report = inspect_staged(
                args.repo_root,
                max_file_bytes=args.max_file_bytes,
                check_gitignore=not args.no_gitignore_check,
            )
    except (OSError, RuntimeError, ValueError) as exc:
        err_report = {
            "schema_version": 1,
            "mode": mode_name,
            "ok": False,
            "checked_count": 0,
            "violation_count": 0,
            "violations": [],
            "error": str(exc),
        }
        if args.json:
            print(json.dumps(err_report, indent=2))
        else:
            print(f"[check-staged] ERROR: {exc}", file=sys.stderr)
        return EXIT_ERROR

    prefix = "[pre-commit]" if report["mode"] == "staged" else "[repo-guard]"
    if args.json:
        print(json.dumps(report, indent=2))
    elif report["ok"]:
        label = (
            "staged file(s)"
            if report["mode"] == "staged"
            else ("tracked file(s)" if report["mode"] == "tracked" else "file(s)")
        )
        print(f"{prefix} OK: {report['checked_count']} {label} passed security checks.")
    else:
        print(
            f"{prefix} BLOCKED: {report['violation_count']} violation(s) found:",
            file=sys.stderr,
        )
        for item in report["violations"]:  # type: ignore[union-attr]
            print(f"  - [{item['rule']}] {item['path']}: {item['detail']}", file=sys.stderr)
        if report["mode"] == "staged":
            print(
                "[pre-commit] Remove the flagged files with 'git restore --staged <path>' "
                "before retrying. Do not bypass with --no-verify.",
                file=sys.stderr,
            )

    return EXIT_OK if report["ok"] else EXIT_VIOLATION


if __name__ == "__main__":
    raise SystemExit(main())
