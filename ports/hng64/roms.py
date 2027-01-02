#!/usr/bin/env python3
"""roms.py SET FOLDER - The images the Hyper Neo Geo 64 program reads, made in FOLDER from the ROM set in the zips there.

SET is MAME's name. The ROMs are found by their CRC-32, so a merged, a split and a full set are all taken. Images that are
there are not made again. After "expect N" come N lines, one for each STEP bytes that are on the card: the install's progress.
"""
import glob
import os
import sys
import zipfile
from array import array

MB = 1 << 20
STEP = 4 * MB
MCU = ("tmp87ph40an.bin", 0xb70df21f)
BIOS = ("bios_export.bin", 0xbbf07ec6)
# an image: its size and its parts, one after the other. A part: its size, how it is made, its ROMs by MAME's names and
# CRC-32
#   plain   as they are, one after the other
#   upper   at the part's end
#   prg     pairs of 16-bit ROMs with their bytes swapped, a 32-bit word's upper and lower half
#   turned  the four bytes of each word the other way round
#   by1xN   N ROMs in turn, a byte of each. by2xN: two bytes
SETS = {
    "fatfurwa": {
        "bios.bin": [(MB // 2, "plain", (BIOS,))],
        "iomcu.bin": [(0x10000, "upper", (MCU,))],
        "nvram.bin": [(0x4000, "turned", (("default_nvram_others", 0xbf1c3e4a),))],
        "samples.bin": [(16 * MB, "plain", (("006sd01a.77", 0x790efb6d), ("006sd02a.78", 0xf7f020c7),
                                            ("006sd03a.79", 0x1a678084), ("006sd04a.80", 0x3c280a5c)))],
        "video.bin": [
            (16 * MB, "by1x2", (("006sc01a.97", 0xf13dffad), ("006sc02a.99", 0xbe79d42a))),
            (16 * MB, "by1x2", (("006sc05a.98", 0x0487297b), ("006sc06a.100", 0x34a76c31))),
            (16 * MB, "by1x2", (("006sc03a.101", 0x16918b73), ("006sc04a.103", 0x9b63cd98))),
            (16 * MB, "by1x2", (("006sc07a.102", 0x7a1c371e), ("006sc08a.104", 0x88232ade))),
            (32 * MB, "by1x4", (("006sp01a.105", 0x087b8c49), ("006sp02a.109", 0xda28631e),
                                ("006sp03a.113", 0xbb87b55b), ("006sp04a.117", 0x2367a536))),
            (32 * MB, "by1x4", (("006sp05a.106", 0x0eb8fd06), ("006sp06a.110", 0xdccc3f75),
                                ("006sp07a.114", 0xcd7baa1b), ("006sp08a.118", 0x9c3044ac))),
            (16 * MB, "plain", (("006tx01a.1", 0xab4c1747), ("006tx02a.2", 0x7854a229),
                                ("006tx03a.3", 0x94edfbd1), ("006tx04a.4", 0x82d61652))),
            (12 * MB, "by2x3", (("006vt01a.17", 0x5c20ed4c), ("006vt02a.18", 0x150eb717),
                                ("006vt03a.19", 0x021cfcaf))),
        ],
        "prg.bin": [(32 * MB, "prg", (("006pr02a.82", 0x8d5de84e), ("006pr01a.81", 0x3830efa1),
                                      ("006pr04a.84", 0xde708d6c), ("006pr03a.83", 0xc811b458)))],
    },
    "buriki": {
        "bios.bin": [(MB // 2, "plain", (BIOS,))],
        "iomcu.bin": [(0x10000, "upper", (MCU,))],
        "samples.bin": [(16 * MB, "plain", (("007sd01a.77", 0x1afb48c6), ("007sd02a.78", 0xc65f1dd5),
                                            ("007sd03a.79", 0x356f25c8), ("007sd04a.80", 0xdabfbbad)))],
        "video.bin": [
            (16 * MB, "by1x2", (("007sc01a.97", 0x4e8300db), ("007sc02a.99", 0xd5855944))),
            (16 * MB, "by1x2", (("007sc05a.98", 0x27f848c1), ("007sc06a.100", 0xc39e9b4c))),
            (16 * MB, "by1x2", (("007sc03a.101", 0xff45c9b5), ("007sc04a.103", 0xe4cb59e9))),
            (16 * MB, "by1x2", (("007sc07a.102", 0x753e7e3d), ("007sc08a.104", 0xb605928e))),
            (32 * MB, "by1x4", (("007sp01a.105", 0x160acae6), ("007sp02a.109", 0x1a55331d),
                                ("007sp03a.113", 0x3f308444), ("007sp04a.117", 0x6b81aa51))),
            (32 * MB, "by1x4", (("007sp05a.106", 0x32d2fa41), ("007sp06a.110", 0xb6f8d7f3),
                                ("007sp07a.114", 0x5caa1cc9), ("007sp08a.118", 0x7a158c67))),
            (16 * MB, "plain", (("007tx01a.1", 0xa7774075), ("007tx02a.2", 0xbc05d5fd),
                                ("007tx03a.3", 0xda9484fb), ("007tx04a.4", 0x02aa3f46))),
            (12 * MB, "by2x3", (("007vt01a.17", 0xf78a0376), ("007vt02a.18", 0xf365f608),
                                ("007vt03a.19", 0xba05654d))),
        ],
        "prg.bin": [(32 * MB, "prg", (("007pr02b.82", 0xa563fed6), ("007pr01b.81", 0xa31202f5),
                                      ("007pr04a.84", 0xbefc7bce), ("007pr03a.83", 0xda5f6105),
                                      ("007pr06a.86", 0x0620fccc), ("007pr05a.85", 0x013e28bc)))],
    },
    "sams64": {
        "bios.bin": [(MB // 2, "plain", (BIOS,))],
        "iomcu.bin": [(0x10000, "upper", (MCU,))],
        "samples.bin": [(16 * MB, "plain", (("002-sd01a.77", 0x6215036b), ("002-sd02a.78", 0x32b28310),
                                            ("002-sd03a.79", 0x53591413)))],
        "video.bin": [
            (8 * MB, "by1x2", (("002-sc01a.41", 0x77c3df69), ("002-sc02a.42", 0x60065174))),
            (8 * MB, "by1x2", (("002-sc05a.45", 0xfd242bee), ("002-sc06a.46", 0x87afc297))),
            (8 * MB, "by1x2", (("002-sc03a.43", 0x5d4a5289), ("002-sc04a.44", 0xaa5536fa))),
            (8 * MB, "by1x2", (("002-sc07a.47", 0xe01e8a95), ("002-sc08a.48", 0xa17464d0))),
            (16 * MB, "by1x4", (("002-sp01a.53", 0xc73cf9b4), ("002-sp02a.54", 0x04b0ecc8),
                                ("002-sp03a.55", 0x13c80b74), ("002-sp04a.56", 0xb1a6a06d))),
            (16 * MB, "by1x4", (("002-sp05a.57", 0xfa71e825), ("002-sp06a.58", 0x1bcfe48e),
                                ("002-sp07a.59", 0xa5049bd7), ("002-sp08a.60", 0xc2e57813))),
            (16 * MB, "plain", (("002-tx01a.1", 0x233749b5), ("002-tx02a.2", 0xd5074be2),
                                ("002-tx03a.3", 0x68c313f7), ("002-tx04a.4", 0xf7dac24f))),
            (12 * MB, "by2x3", (("002-vt01a.17", 0x403fd7fd), ("002-vt02a.18", 0xe1885905),
                                ("002-vt03a.19", 0x2074a6a6))),
            (12 * MB, "by2x3", (("002-vt04a.20", 0xaefc4d94), ("002-vt05a.21", 0xd32ee9cb),
                                ("002-vt06a.22", 0x13bf3636))),
        ],
        "prg.bin": [(32 * MB, "prg", (("002-pro2a.82", 0x803ed2eb), ("002-pro1a.81", 0xe5b907c5),
                                      ("002-pro4a.84", 0x5a8291e9), ("002-pro3a.83", 0x582156a7)))],
    },
    "sams64_2": {
        "bios.bin": [(MB // 2, "plain", (BIOS,))],
        "iomcu.bin": [(0x10000, "upper", (MCU,))],
        "samples.bin": [(16 * MB, "plain", (("005sd01a.77", 0x8f68150f), ("005sd02a.78", 0x6b4da6a0),
                                            ("005sd03a.79", 0xa529fab3), ("005sd04a.80", 0xdca95ead)))],
        "video.bin": [
            (16 * MB, "by1x2", (("005sc01a.97", 0x7f11cda9), ("005sc02a.99", 0x87d1e1a7))),
            (16 * MB, "by1x2", (("005sc05a.98", 0x4475a3f8), ("005sc06a.100", 0x41c0fbbd))),
            (16 * MB, "by1x2", (("005sc03a.101", 0xa5d4c535), ("005sc04a.103", 0x14930d77))),
            (16 * MB, "by1x2", (("005sc07a.102", 0x3505b198), ("005sc08a.104", 0x3139e413))),
            (32 * MB, "by1x4", (("005sp01a.105", 0x68eefee5), ("005sp02a.109", 0x5d9a49b9),
                                ("005sp03a.113", 0x9b6530fe), ("005sp04a.117", 0xd4e422ce))),
            (32 * MB, "by1x4", (("005sp05a.106", 0xd8b1fb26), ("005sp06a.110", 0x87ed72a0),
                                ("005sp07a.114", 0x8eb3c173), ("005sp08a.118", 0x05486fbc))),
            (16 * MB, "plain", (("005tx01a.1", 0x05a4ceb7), ("005tx02a.2", 0xb7094c69),
                                ("005tx03a.3", 0x34764891), ("005tx04a.4", 0x6be50882))),
            (12 * MB, "by2x3", (("005vt01a.17", 0x48a61479), ("005vt02a.18", 0xba9100c8),
                                ("005vt03a.19", 0xf54a28de))),
            (12 * MB, "by2x3", (("005vt04a.20", 0x57ad79c7), ("005vt05a.21", 0x49c82bec),
                                ("005vt06a.22", 0x7ba05b6c))),
        ],
        "prg.bin": [(32 * MB, "prg", (("005pr02a.82", 0x38b9e6b3), ("005pr01a.81", 0xa69d7700),
                                      ("005pr04a.84", 0x6b504852), ("005pr03a.83", 0x0bc738a8),
                                      ("005pr06a.86", 0xc09fa615), ("005pr05a.85", 0x32a743d3),
                                      ("005pr08a.88", 0xd094eb67), ("005pr07a.87", 0x44286ad3)))],
    },
    "roadedge": {
        "bios.bin": [(MB // 2, "plain", (BIOS,))],
        "iomcu.bin": [(0x10000, "upper", (MCU,))],
        "samples.bin": [(16 * MB, "plain", (("001sd01a.77", 0xa851da99), ("001sd02a.78", 0xca5cec15)))],
        "video.bin": [
            (8 * MB, "by1x2", (("001sc01a.41", 0x084395a1), ("001sc02a.42", 0x51dd19e3))),
            (8 * MB, "by1x2", (("001sc03a.43", 0x0b6f3e19), ("001sc04a.44", 0x256c8c1c))),
            (16 * MB, "by1x4", (("001sp01a.53", 0x7a469453), ("001sp02a.54", 0x6b9a3de0),
                                ("001sp03a.55", 0xefbbd391), ("001sp04a.56", 0x1a0eb173))),
            (16 * MB, "plain", (("001tx01a.1", 0xf6539bb9), ("001tx02a.2", 0xf1d139d3),
                                ("001tx03a.3", 0x22a375bd), ("001tx04a.4", 0x288a5bd5))),
            (12 * MB, "by2x3", (("001vt01a.17", 0x1a748e1b), ("001vt02a.18", 0x449f94d0),
                                ("001vt03a.19", 0x50ac8639))),
        ],
        "prg.bin": [(32 * MB, "prg", (("001pr02b.82", 0xb9aa4ad3), ("001pr01b.81", 0xeffbac30)))],
    },
    "xrally": {
        "bios.bin": [(MB // 2, "plain", (BIOS,))],
        "iomcu.bin": [(0x10000, "upper", (MCU,))],
        "samples.bin": [(16 * MB, "plain", (("003-sd01a.77", 0xc43898ff), ("003-sd02a.78", 0x079a3d5a),
                                            ("003-sd03a.79", 0x96c0991a)))],
        "video.bin": [
            (8 * MB, "by1x2", (("003-sc01a.41", 0xbc608584), ("003-sc02a.42", 0xc810e9e2))),
            (8 * MB, "by1x2", (("003-sc03a.43", 0x12724653), ("003-sc04a.44", 0xb0062c4d))),
            (16 * MB, "by1x4", (("003-sp01a.53", 0x12a329dc), ("003-sp02a.54", 0xee9e5338),
                                ("003-sp03a.55", 0x6fa8dff9), ("003-sp04a.56", 0xa98eec07))),
            (16 * MB, "plain", (("003-tx01a.1", 0x83ea2178), ("003-tx02a.2", 0x7912f4be),
                                ("003-tx03a.3", 0xa319c94e), ("003-tx04a.4", 0x16d7805b))),
            (12 * MB, "by2x3", (("003-vt01a.17", 0x3e5e275d), ("003-vt02a.18", 0xda7b956e),
                                ("003-vt03a.19", 0x4fe72cb7))),
        ],
        "prg.bin": [(32 * MB, "prg", (("003-pr02a.82", 0xc4dd4f18), ("003-pr01a.81", 0x4e160388)))],
    },
    "bbust2": {
        "bios.bin": [(MB // 2, "plain", (BIOS,))],
        "iomcu.bin": [(0x10000, "upper", (MCU,))],
        "samples.bin": [(16 * MB, "plain", (("004-sd01a.77", 0x2ef868bd), ("004-sd02a.78", 0x07fb3135),
                                            ("004-sd03a.79", 0x42571f1d)))],
        "video.bin": [
            (8 * MB, "by1x2", (("004-sc01a.41", 0x0b52987e), ("004-sc02a.42", 0x6b55309d))),
            (8 * MB, "by1x2", (("004-sc03a.43", 0x17302f01), ("004-sc04a.44", 0xdb31d73c))),
            (16 * MB, "by1x4", (("004-sp01a.53", 0x72fe73c3), ("004-sp02a.54", 0x1ece1cff),
                                ("004-sp03a.55", 0x9049ab14), ("004-sp04a.56", 0x8f7fb914))),
            (16 * MB, "by1x4", (("004-sp05a.57", 0x440ce760), ("004-sp06a.58", 0xfc24d2e5),
                                ("004-sp07a.59", 0xbc580b81), ("004-sp08a.60", 0xd6c69bea))),
            (16 * MB, "plain", (("004-tx01a.1", 0x12a78a20), ("004-tx02a.2", 0xa36c6c34),
                                ("004-tx03a.3", 0xf46377c0), ("004-tx04a.4", 0xb5f0ef01))),
            (12 * MB, "by2x3", (("004-vt01a.17", 0x25ebbf9b), ("004-vt02a.18", 0x279fc216),
                                ("004-vt03a.19", 0xe0cf6a42))),
        ],
        "prg.bin": [(32 * MB, "prg", (("004-pr02a.82", 0x8c55a988), ("004-pr01a.81", 0x7b836ece),
                                      ("004-pr04a.84", 0x9258312b), ("004-pr03a.83", 0xf25a82dd)))],
    },
}


def fail(why):
    print(why, flush=True)
    sys.exit(1)


def steps(size):
    return -(-size // STEP)


class Image:
    """an image's file, written a STEP at a time. Each is on the card before its line comes: in memory alone, the lines
    would run ahead of the card and the last one would wait for it"""

    def __init__(self, path, name, size):
        self.f, self.name, self.size, self.at = open(path, "wb", buffering=0), name, size, 0

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.f.close()

    def tell(self):
        return self.at

    def write(self, data):
        data = memoryview(data).cast("B")
        while data:
            n = self.f.write(data[:STEP - self.at % STEP])
            self.at += n
            data = data[n:]
            if self.at % STEP == 0 or self.at == self.size:
                os.fsync(self.f.fileno())
                print("%s %d/%d" % (self.name, steps(self.at), steps(self.size)), flush=True)


def write_part(f, size, how, roms, read):
    """one part, a few ROMs in memory at a time"""
    start = f.tell()
    if how == "upper":
        f.write(bytes(size - sum(len(read(r)) for r in roms)))
    if how in ("plain", "upper"):
        for r in roms:
            f.write(read(r))
    elif how == "turned":
        words = array("I", b"".join(read(r) for r in roms))
        words.byteswap()
        f.write(words.tobytes())
    elif how == "prg":
        for i in range(0, len(roms), 2):
            both = None
            for k in (0, 1):
                half = array("H", read(roms[i + k]))
                half.byteswap()
                if both is None:
                    both = array("H", bytes(4 * len(half)))
                both[k::2] = half
            f.write(both)
    else:
        code, n = "B" if how[2] == "1" else "H", int(how[4])
        both = None
        for k, r in enumerate(roms):
            one = array(code, read(r))
            if both is None:
                both = array(code, bytes(len(one) * one.itemsize * n))
            both[k::n] = one
        f.write(both)
    f.write(bytes(size - (f.tell() - start)))


def main():
    name, folder = sys.argv[1:3]
    images = {n: (sum(p[0] for p in parts), parts) for n, parts in SETS[name].items()}
    wanted = [n for n, (size, _) in images.items()
              if not os.path.isfile(os.path.join(folder, n)) or os.path.getsize(os.path.join(folder, n)) != size]
    print("expect %d" % sum(steps(images[n][0]) for n in wanted), flush=True)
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
    missing = [rom for n in wanted for part in images[n][1] for rom, crc in part[2] if crc not in found]
    if missing:
        fail("MAME's %s set is not complete: %s missing%s" % (
            name, ", ".join(missing[:3]) + (" and %d more" % (len(missing) - 3) if len(missing) > 3 else ""),
            " (%s cannot be read)" % ", ".join(broken) if broken else ""))
    for n in wanted:
        path = os.path.join(folder, n)
        try:
            with Image(path + ".new", n, images[n][0]) as f:
                for size, how, roms in images[n][1]:
                    write_part(f, size, how, roms, lambda r: found[r[1]][0].read(found[r[1]][1]))
            os.replace(path + ".new", path)
        except (OSError, zipfile.BadZipFile, zipfile.zlib.error, NotImplementedError) as e:
            if os.path.exists(path + ".new"):
                os.remove(path + ".new")
            fail("%s could not be made: %s" % (n, e))


if __name__ == "__main__":
    main()
