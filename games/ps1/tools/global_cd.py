#!/usr/bin/env python3
"""Decifra ed estrae GLOBAL.CD di Gekido: Urban Fighters (PS1, SLES-01241).

Cifratura: plain[i] = enc[i] - KEY[i % 32] - (i % 256)   (mod 256)
con KEY = "Sony Computer Entertainment" riempita di spazi fino a 32 byte.

TOC all'inizio, voci da 0x28 byte:
  +0x00 nome (0x1C byte, es. "\\SELE.EXE;0")
  +0x1C u32 dimensione
  +0x20 u32 offset nel file
  +0x24 u32 checksum
Uso: global_cd.py GLOBAL.CD cartella_output
"""
import os, struct, sys

KEY = b"Sony Computer Entertainment".ljust(32, b" ")


def decrypt(data: bytes) -> bytes:
    table = bytes(((KEY[i % 32] + i) & 0xFF) for i in range(256))
    return bytes((b - table[i & 0xFF]) & 0xFF for i, b in enumerate(data))


def main():
    src, out = sys.argv[1], sys.argv[2]
    data = decrypt(open(src, "rb").read())
    off = 0
    while data[off] == ord("\\"):
        name = data[off:off + 0x1C].split(b"\0")[0].decode().split(";")[0].lstrip("\\")
        size, pos, _crc = struct.unpack_from("<III", data, off + 0x1C)
        dst = os.path.join(out, *name.split("\\"))
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        with open(dst, "wb") as f:
            f.write(data[pos:pos + size])
        print(f"{pos:08x} {size:9d}  {name}")
        off += 0x28


if __name__ == "__main__":
    main()
