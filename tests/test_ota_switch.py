#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Which update packages this build accepts, on the computer: python3 tests/test_ota_switch.py [PACKAGE.fwsc ...]

The real staged ota.c runs against simulated flash. Packages with this build's loader, with another firmware's
loader and with damaged loaders are made here; each .fwsc named on the command line
must be accepted on its own instrument and refused on the other."""
import struct, subprocess, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "board"), str(ROOT / "board/vendor/tools")]
import fm1pkg_make as pkg
import lz4blk
from ota_stage import loader_header, stage

crc16 = pkg.crc16
AREA = 0xE0000


def head(crc, a, b, flags):
    h = bytearray(32)
    struct.pack_into("<HIIB", h, 2, crc, a, b, flags)
    h[13:16] = b"\xff\xff\xff"
    h[16:26] = b"LOADER.BIN"
    struct.pack_into("<H", h, 0, crc16(h[2:]))
    return bytes(h)


def loader(fill, size=9000, marker=b"FELUCCA-LOADER-1"):
    """ota.bin in the layout of ldr_wrap (board/vendor/tools/build.py)."""
    image = bytes(8) + marker + bytes((i * fill + (i >> 8)) & 255 for i in range(size - 24))
    blocks = b""
    for i in range(0, len(image), 4096):
        c = lz4blk.compress(image[i:i + 4096])
        blocks += struct.pack("<II", len(c), len(image[i:i + 4096])) + c
    body = head(crc16(image), len(image), 0x01C0A800, 0) + blocks
    return head(crc16(body), 0x20, len(body), 0x41) + body


def logical(fwsc):
    """Drop the identity bytes: the host serves the package without them."""
    return b"".join(fwsc[i * 0x30:i * 0x30 + 0x2F] for i in range(20)) + fwsc[20 * 0x30:]


def package(ota, size=0x93000):
    return logical(pkg.ufw(bytes(size), ota, "FM-1_999999"))


def entry(ufw, kind):
    for i in range(2):
        e = bytearray(ufw[0x40 + i * 0x50:0x90 + i * 0x50])
        pkg.enc(e, 0, 0x50)
        if struct.unpack_from("<H", e)[0] == kind:
            at, size = struct.unpack_from("<II", e, 8)
            return ufw[at:at + size]
    raise SystemExit("no such entry")


def main():
    failed = 0
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        own, other = loader(7), loader(11, 10000)
        (tmp / "ota.c").write_text(stage((ROOT / "board/vendor/firmware/src/ota.c").read_text()))
        (tmp / "elite_ota_loader.inc").write_text(loader_header(own))
        for model, define in (("fm1", "-DBOARD_FM1=1"), ("smk", "-DBOARD_SMK37=1")):
            subprocess.run(["cc", "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function", define,
                            f"-I{tmp}", f"-I{ROOT}", str(ROOT / "tests/ota_switch_host.c"), "-o", str(tmp / model)],
                           check=True)

        def run(name, data, accept, ota=None, confirm=1, bad_write=-1, model="fm1"):
            nonlocal failed
            (tmp / "p").write_bytes(data)
            out = subprocess.run([tmp / model, tmp / "p", str(confirm), str(bad_write), tmp / "area"],
                                 check=True, capture_output=True, text=True).stdout
            rc, committed, erases, staged = map(int, out.split())
            area = (tmp / "area").read_bytes()
            good = bool(committed) == accept and (rc == 0) == accept
            if accept:
                good &= area[32:32 + len(ota) - 32] == ota[32:] and staged == len(ota)
            failed += not good
            print("PASS " if good else "FAIL ", name, f"(result {rc}, staged {staged} B)")

        run("this build's own loader", package(own), True, own)
        run("another firmware's loader", package(other), True, other)
        broken = bytearray(other)
        broken[-1] ^= 1
        run("a loader whose checksum is wrong is refused", package(bytes(broken)), False)
        body = bytearray(other[32:])
        struct.pack_into("<I", body, 32, 0x7fff)          # a whole checksum over a block that cannot be unpacked
        run("a loader the boot stub would not start is refused",
            package(head(crc16(body), 0x20, len(body), 0x41) + bytes(body)), False)
        run("a loader that is not a known one is refused", package(loader(7, marker=b"SOME-OTHER-LOADR")), False)
        run("another firmware's loader, one bad flash write", package(other), False, bad_write=3)
        run("another firmware's loader, no confirmation from the host", package(other), False, confirm=0)
        run("another firmware's loader, one bad write inside it", package(other), False, bad_write=1)
        run("another firmware's loader, in a package with sound banks", package(other, 0x100000), True, other)
        run("a flash image of any other size is refused", package(other, 0xA0000), False)
        run("an SMK-37 refuses an FM-1 package with sound banks", package(other, 0x100000), False, model="smk")
        run("an SMK-37 package is refused on an FM-1", package(other, 0x9D000), False)
        run("an SMK-37 still takes its own loader", package(own, 0x9D000), True, own, model="smk")
        run("an SMK-37 refuses an FM-1 package", package(other), False, model="smk")
        run("an SMK-37 takes another SMK-37 firmware's loader", package(other, 0x9D000), True, other, model="smk")
        run("an SMK-37 refuses a loader whose checksum is wrong", package(bytes(broken), 0x9D000), False, model="smk")
        for path in sys.argv[1:]:
            data = logical(Path(path).read_bytes())
            model = "smk" if len(entry(data, 0)) == 0x9D000 else "fm1"
            for on in ("fm1", "smk"):
                run(f"{Path(path).name} on {on}", data, on == model, entry(data, 100), model=on)
    print("test_ota_switch:", "FAIL" if failed else "PASS")
    return bool(failed)


if __name__ == "__main__":
    sys.exit(main())
