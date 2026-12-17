"""Run original homebrew through the actual player in a temporary directory."""

from pathlib import Path
import re
import subprocess
import sys
import tempfile


def ribbons(pal: bool) -> bytes:
    """Scrolling Mode 0 diagonals. Press B to change the backdrop."""
    code = bytearray([0x78])  # SEI

    def write(address: int, value: int) -> None:
        code.extend((0xA9, value, 0x8D, address & 255, address >> 8))

    write(0x2100, 0x80)  # forced blank
    write(0x2133, 4 if pal else 0)
    write(0x2107, 4)  # BG1 tilemap at word $0400, all cells initially tile zero
    write(0x2115, 0x80)
    write(0x2116, 0)
    write(0x2117, 0)
    for i in range(8):
        write(0x2118, (0x7171 >> i) & 255)
        write(0x2119, (0x3838 >> i) & 255)
    write(0x2121, 0)
    for color in (0x2804, 0x6BC4, 0x6FDF, 0x3E7F):
        write(0x2122, color & 255)
        write(0x2122, color >> 8)
    write(0x212C, 1)  # enable BG1
    write(0x2100, 15)
    code.extend((0xA2, 0))  # LDX #0
    loop = len(code)
    code.extend((0xAD, 0x12, 0x42, 0x30, 0xFB))  # wait until visible
    code.extend((0xAD, 0x12, 0x42, 0x10, 0xFB))  # then wait for VBlank
    code.extend((0xE8, 0x8E, 0x0D, 0x21, 0x9C, 0x0D, 0x21))  # scroll
    write(0x4016, 1)
    write(0x4016, 0)
    write(0x2121, 0)
    code.extend((0xAD, 0x16, 0x40, 0x29, 1, 0xF0, 2, 0xA9, 31))
    code.extend((0x8D, 0x22, 0x21))
    write(0x2122, 0x28)
    code.extend((0x4C, loop & 255, 0x80 + (loop >> 8)))

    rom = bytearray(65536 if pal else 32768)
    start = len(rom) - 32768
    rom[start:start + len(code)] = code
    rom[-64:-43] = b"EBN RIBBONS".ljust(21)
    rom[-43:-38] = bytes([0x21 if pal else 0x20, 0, 6 if pal else 5, 0, 2 if pal else 1])
    rom[-4:-2] = bytes([0, 0x80])
    checksum = (sum(rom) + 510) & 65535
    rom[-36:-32] = (checksum ^ 65535).to_bytes(2, "little") + checksum.to_bytes(2, "little")
    return bytes(512 if pal else 0) + rom


def check(exe: Path, frames: int) -> None:
    with tempfile.TemporaryDirectory() as temp:
        def run(*args: str | Path, expected: int = 0) -> str:
            result = subprocess.run([exe, *args], cwd=temp, text=True, capture_output=True, timeout=30)
            if result.returncode != expected:
                raise RuntimeError(f"{args}: exit {result.returncode}, {result.stdout} {result.stderr}")
            return result.stdout

        for pal, region, suffix in [(False, "NTSC", ".sfc"), (True, "PAL", ".smc")]:
            path = Path(temp) / ("Faixas ação " + region + suffix)
            image = ribbons(pal)
            path.write_bytes(image)
            args = [path] if pal else ["--rom", path]
            output = run(*args, "--max-frames", str(frames), "--no-vsync")
            print(output.strip())
            timing = re.search(rf"Emulated frames: {frames} \| elapsed ns: (\d+)", output)
            if not timing or region not in output or int(timing[1]) < frames * 16_000_000:
                raise RuntimeError("Cartridge did not run at the expected minimum duration")
            run("--rom", path, "--capture-bmp", path, expected=2)
            if path.read_bytes() != image:
                raise RuntimeError("Input file changed")
            path.unlink()
        run("--rom", path, expected=1)
        path.write_bytes(bytes(32768))
        run("--rom", path, expected=1)
        if list(Path(temp).iterdir()) != [path]:
            raise RuntimeError("Unexpected output file")


if __name__ == "__main__":
    check(Path(sys.argv[1]).resolve(), int(sys.argv[2]) if len(sys.argv) > 2 else 6)
