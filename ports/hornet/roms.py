#!/usr/bin/env python3
"""roms.py SET FOLDER - The images the Hornet program reads, made in FOLDER from the ROM set in the zips there.

SET is MAME's name. The ROMs are found by their CRC-32, so a merged, a split and a full set are all taken. nvram.bin,
the board's default memory, is a copy of a file in eeprom/ beside this script. Images that are there are not made again.
"""
import glob
import os
import sys
import zipfile
from array import array

MB = 1 << 20
# an image: its size, how it is made, its ROMs by MAME's names and CRC-32
#   words   16-bit ROMs with their bytes swapped, one after the other
#   pairs   pairs of such ROMs, a 32-bit word's upper and lower half
#   plain   as they are, one after the other
#   eeprom  the file of that name in eeprom/
SETS = {
    "gradius4": {
        "datarom.bin": (8 * MB, "pairs", (("837a04.16t", 0x18453b59), ("837a05.14t", 0x77178633))),
        "cgrom.bin": (16 * MB, "pairs", (("837a13.24u", 0xd86e10ff), ("837a14.32u", 0xff1b5d18),
                                         ("837a15.24v", 0xe0620737), ("837a16.32v", 0xbb7a7558))),
        "audiocpu.bin": (0x80000, "plain", (("837a08.7s", 0xc3a7ff56),)),
        "rfsnd.bin": (8 * MB, "plain", (("837a09.16p", 0xfb8f3dc2), ("837a10.14p", 0x1419cad2))),
        "nvram.bin": (0x2000, "eeprom", "gradius4.eeprom"),
        "prgrom.bin": (2 * MB, "words", (("837c01.27p", 0xce003123),)),
    },
    "nbapbp": {
        "datarom.bin": (8 * MB, "pairs", (("778a04.16t", 0x62c70132), ("778a05.14t", 0x03249803))),
        "cgrom.bin": (16 * MB, "pairs", (("778a13.24u", 0x47fda9cc), ("778a14.32u", 0xdb0c278d),
                                         ("778a15.24v", 0xd176ad0d), ("778a16.32v", 0x6c0f46ea))),
        "audiocpu.bin": (0x80000, "plain", (("778a08.7s", 0x6259b4bf),)),
        "rfsnd.bin": (16 * MB, "plain", (("778a09.16p", 0xe8c6fd93), ("778a10.14p", 0xc6a0857b),
                                         ("778a11.12p", 0x40199382), ("778a12.9p", 0x27d0c724))),
        "security.bin": (548, "plain", (("security_eeprom_uab", 0xbdef9a1f),)),
        "nvram.bin": (0x2000, "eeprom", "nbapbp.eeprom"),
        "prgrom.bin": (2 * MB, "words", (("778b01.27p", 0x8dca96b5),)),
    },
    "thrilldgeu": {
        "datarom.bin": (8 * MB, "pairs", (("713a04.16t", 0xc994aaa8), ("713a05.14t", 0x6f1e6802))),
        "cgrom.bin": (16 * MB, "pairs", (("713a13.24u", 0xb795c66b), ("713a14.32u", 0x5275a629))),
        "audiocpu.bin": (0x80000, "plain", (("713a08.7s", 0x6a72a825),)),
        "rfsnd.bin": (8 * MB, "plain", (("713a09.16p", 0x058f250a), ("713a10.14p", 0x27f9833e))),
        "nvram.bin": (0x2000, "eeprom", "thrilldgeu.eeprom"),
        "prgrom.bin": (2 * MB, "words", (("713ab01.27p", 0xa005d728),)),
    },
    "terabrst": {
        "datarom.bin": (8 * MB, "pairs", (("715a04.16t", 0x00d9567e), ("715a05.14t", 0x462d53bf))),
        "cgrom.bin": (16 * MB, "pairs", (("715a13.24u", 0xdbff58a1), ("715a14.32u", 0xbbb36be3))),
        "audiocpu.bin": (0x80000, "plain", (("715a08.7s", 0x3aa2f4a5),)),
        "rfsnd.bin": (8 * MB, "plain", (("715a09.16p", 0x65845866), ("715a10.14p", 0x294fe71b))),
        "nvram.bin": (0x2000, "eeprom", "terabrst.eeprom"),
        "prgrom.bin": (4 * MB, "pairs", (("715l02.25p", 0x79586f19), ("715l03.22p", 0xc193021e))),
    },
}


def fail(why):
    print(why, flush=True)
    sys.exit(1)


def swapped(data):
    words = array("H", data)
    words.byteswap()
    return words


EEPROM = os.path.join(os.path.dirname(os.path.abspath(__file__)), "eeprom")


def default(name, size):
    path = os.path.join(EEPROM, name)
    try:
        with open(path, "rb") as f:
            data = f.read()
    except OSError as e:
        fail("%s cannot be read (%s): install the game again" % (path, e.strerror))
    if len(data) != size:
        fail("%s is damaged (%d bytes, not %d): install the game again" % (path, len(data), size))
    return data


def make(how, roms):
    if how == "plain":
        return b"".join(roms)
    if how == "words":
        return b"".join(swapped(r).tobytes() for r in roms)
    out = []
    for hi, lo in zip(roms[0::2], roms[1::2]):
        both = array("H", bytes(len(hi) + len(lo)))
        both[0::2], both[1::2] = swapped(hi), swapped(lo)
        out.append(both.tobytes())
    return b"".join(out)


def main():
    name, folder = sys.argv[1:3]
    images = SETS[name]
    wanted = [n for n, (size, _, _) in images.items()
              if not os.path.isfile(os.path.join(folder, n)) or os.path.getsize(os.path.join(folder, n)) != size]
    print("expect %d" % len(wanted), flush=True)
    if not wanted:
        return
    found, broken = {}, []
    for path in sorted(glob.glob(os.path.join(glob.escape(folder), "*.[zZ][iI][pP]"))):
        try:
            z = zipfile.ZipFile(path)
        except (OSError, zipfile.BadZipFile):
            broken.append(os.path.basename(path))
            continue
        for i in z.infolist():
            found.setdefault(i.CRC, (z, i))
    missing = [rom for n in wanted if images[n][1] != "eeprom" for rom, crc in images[n][2] if crc not in found]
    if missing:
        fail("MAME's %s set is not complete: %s missing%s" % (
            name, ", ".join(missing[:3]) + (" and %d more" % (len(missing) - 3) if len(missing) > 3 else ""),
            " (%s cannot be read)" % ", ".join(broken) if broken else ""))
    defaults = {n: default(images[n][2], images[n][0]) for n in wanted if images[n][1] == "eeprom"}
    for n in wanted:
        size, how, roms = images[n]
        path = os.path.join(folder, n)
        try:
            data = defaults[n] if n in defaults else make(how, [found[crc][0].read(found[crc][1]) for _, crc in roms])
            with open(path + ".new", "wb") as f:
                f.write(data.ljust(size, b"\0"))
                f.flush()
                os.fsync(f.fileno())
            os.replace(path + ".new", path)
        except (OSError, zipfile.BadZipFile, zipfile.zlib.error, NotImplementedError) as e:
            if os.path.exists(path + ".new"):
                os.remove(path + ".new")
            fail("%s could not be made: %s" % (n, e))
        print(n, flush=True)


if __name__ == "__main__":
    main()
