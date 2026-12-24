#!/usr/bin/env python3
"""Generates a minimal, original, zero-copyright N64 .z64 header fixture and .zip wrapper."""

from pathlib import Path
import struct
import sys
import zipfile


def make_minimal_z64() -> bytes:
    rom = bytearray(8192)
    # Standard big-endian N64 header magic (0x80371240), clock rate, PC, release, CRCs.
    struct.pack_into(">IIIIII", rom, 0, 0x80371240, 0x0000000F, 0x80000400, 0x00001444, 0, 0)
    title = b"GIZLET N64 SMOKE    "
    rom[0x20 : 0x20 + len(title)] = title
    rom[0x3B:0x40] = b"NGZE\x00"
    return bytes(rom)


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit(f"usage: {sys.argv[0]} OUT_DIR")
    out_dir = Path(sys.argv[1])
    out_dir.mkdir(parents=True, exist_ok=True)

    z64 = make_minimal_z64()
    z64_path = out_dir / "test.z64"
    z64_path.write_bytes(z64)

    zip_path = out_dir / "test.zip"
    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        zf.writestr("test.z64", z64)


if __name__ == "__main__":
    main()
