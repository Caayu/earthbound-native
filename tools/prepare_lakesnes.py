"""Prepare only the audited LakeSnes modules in the build tree (ADR-0008)."""

import hashlib
import io
from pathlib import Path
import re
import sys
import tarfile
from urllib.request import urlopen

REVISION = "9db90b86e46a377609305e298dd92d71cd1d4c8a"
SHA256 = "9cddcb8ebf233856b02c27d2b79e9e4d115ca866c114ab6a8e0bf31184249cfb"
URL = f"https://codeload.github.com/angelo-wf/LakeSnes/tar.gz/{REVISION}"


def prepare(destination: Path, modules: list[str]) -> None:
    with urlopen(URL, timeout=60) as response:
        data = response.read()
    if hashlib.sha256(data).hexdigest() != SHA256:
        raise ValueError("Unexpected LakeSnes archive digest")

    destination.mkdir(parents=True, exist_ok=True)
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:gz") as archive:
        def read(name: str) -> bytes:
            with archive.extractfile(f"LakeSnes-{REVISION}/{name}") as entry:
                return entry.read()

        for module in modules:
            for suffix in (".c", ".h"):
                filename = module + suffix
                source = read("snes/" + filename)
                if filename == "apu.c":
                    # Drop both the firmware table and its read path before writing.
                    source = re.sub(rb"static const uint8_t bootRom\[.*?\};",
                                    b'#include "spc_upload.h"', source, flags=re.S)
                    source = re.sub(rb"  if\(apu->romReadable && adr >= 0xffc0\) \{[^}]*\}",
                                    b"", source)
                    source = source.replace(b"spc_runOpcode(apu->spc);",
                                            b"if (spc_upload(apu)) apu_cycle(apu);\n"
                                            b"    else spc_runOpcode(apu->spc);")
                    if b"bootRom" in source or b"spc_upload(apu)" not in source:
                        raise ValueError("Unexpected LakeSnes APU implementation")
                (destination / filename).write_bytes(source)
        (destination / "LICENSE.txt").write_bytes(read("LICENSE.txt"))


if __name__ == "__main__":
    prepare(Path(sys.argv[1]), sys.argv[2:])
