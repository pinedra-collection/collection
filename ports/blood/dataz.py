#!/usr/bin/env python3
"""dataz.py - takes files out of an InstallShield 3 archive (a CD's data.z), on the MiSTer, with Python alone.

  dataz.py list ARCHIVE [PATTERN ...]             "SIZE PATH" a file
  dataz.py lines ARCHIVE [PATTERN ...]            how many lines `extract` will print for them
  dataz.py extract ARCHIVE FOLDER [PATTERN ...]   the files into FOLDER, a line "NAME" a megabyte and a file

A PATTERN is a file's name without its folder, in any case, with * ? and [..]; without one, every file. The files
go into FOLDER without the archive's folders, their names in capitals. A file is written under another name and
gets its own when all of it is there and its size is the archive's. What is wrong is said in the last line, and
the status is 1.

The archive (WindyCityJess, after the layout that Wolfgang Frisch's unshieldv3 documents): 13 5D 65 8C 3A 01 02
00, a header of 51 bytes with the table's place at 41 and the number of folders at 49; the table has an entry a
folder (its files' number, the entry's length, the name), then an entry a file in the folders' order (the sizes
at 3 and 7, the data's place at 11, the entry's length at 23, the attributes at 25, the name's length at 29, the
name). A file's data is as it is (attribute 10h) or packed by PKWARE's Data Compression Library ("implode"): the
format as Mark Adler's blast.c (zlib/contrib/blast) describes it, read here through tables of whole codes.
"""
import fnmatch
import os
import struct
import sys

SIGNATURE = bytes((0x13, 0x5D, 0x65, 0x8C, 0x3A, 0x01, 0x02, 0x00))
PIECE = int(os.environ.get("DATAZ_PIECE", "8"))     # the bytes taken from the stream at a time

# the code lengths of the literals, the lengths and the distances: a byte is a count (the high four bits, plus one)
# and a length (the low four)
LITERALS = (11, 124, 8, 7, 28, 7, 188, 13, 76, 4, 10, 8, 12, 10, 12, 10, 8, 23, 8, 9, 7, 6, 7, 8, 7, 6, 55, 8, 23,
            24, 12, 11, 7, 9, 11, 12, 6, 7, 22, 5, 7, 24, 6, 11, 9, 6, 7, 22, 7, 11, 38, 7, 9, 8, 25, 11, 8, 11, 9,
            12, 8, 12, 5, 38, 5, 38, 5, 11, 7, 5, 6, 21, 6, 10, 53, 8, 7, 24, 10, 27, 44, 253, 253, 253, 252, 252,
            252, 13, 12, 45, 12, 45, 12, 61, 12, 45, 44, 173)
LENGTHS = (2, 35, 36, 53, 38, 23)
DISTANCES = (2, 20, 53, 230, 247, 151, 248)
BASE = (3, 2, 4, 5, 6, 7, 8, 9, 10, 12, 16, 24, 40, 72, 136, 264)
EXTRA = (0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8)


class Bad(Exception):
    pass


def table(compact):
    """The codes of one alphabet as a list that the stream's next bits index: (symbol, the code's length).

    The codes are canonical, the shorter first and in the symbols' order within a length; the stream has a code's
    bits inverted, its first bit first."""
    lengths = []
    for b in compact:
        lengths += [b & 15] * ((b >> 4) + 1)
    top = max(lengths)
    codes = [None] * (1 << top)
    code = 0
    for n in range(1, top + 1):
        for symbol, length in enumerate(lengths):
            if length != n:
                continue
            bits = 0
            for i in range(n):
                if not (code >> (n - 1 - i)) & 1:
                    bits |= 1 << i
            for rest in range(0, 1 << top, 1 << n):
                codes[bits | rest] = (symbol, n)
            code += 1
        code <<= 1
    return codes, (1 << top) - 1


LIT, LIT_MASK = table(LITERALS)
LEN, LEN_MASK = table(LENGTHS)
DIST, DIST_MASK = table(DISTANCES)


def explode(data, size, tick=None):
    """The bytes that PKWARE's library packed into data; size is how many they must be. tick(n) is called now and
    then with the number of bytes made so far."""
    if len(data) < 2 or data[0] > 1 or not 4 <= data[1] <= 6:
        raise Bad("is not packed the way InstallShield 3 packs")
    coded, far = data[0], data[1]
    far_mask = (1 << far) - 1
    out = bytearray()
    pos = 2
    buf = count = 0                 # the stream's bits not yet used, the next one lowest
    try:
        while True:
            if count < 32:          # a code and what follows it are 30 bits at most
                if count < 0 or len(out) > size:
                    raise Bad("ends early or is damaged")
                piece = data[pos:pos + PIECE]
                buf |= int.from_bytes(piece, "little") << count
                count += 8 * len(piece)
                pos += PIECE
                if tick:
                    tick(len(out))
            if not buf & 1:         # a byte as it is
                if coded:
                    symbol, n = LIT[(buf >> 1) & LIT_MASK]
                    out.append(symbol)
                    buf >>= n + 1
                    count -= n + 1
                elif buf & 0x40200:
                    out.append((buf >> 1) & 255)
                    buf >>= 9
                    count -= 9
                else:               # three in a row, which sound and pictures are full of: at once
                    out += bytes(((buf >> 1) & 255, (buf >> 10) & 255, (buf >> 19) & 255))
                    buf >>= 27
                    count -= 27
                continue
            symbol, n = LEN[(buf >> 1) & LEN_MASK]
            more = EXTRA[symbol]
            length = BASE[symbol] + ((buf >> (n + 1)) & ((1 << more) - 1))
            buf >>= n + 1 + more
            count -= n + 1 + more
            if length == 519:       # the end
                break
            symbol, n = DIST[buf & DIST_MASK]
            if length == 2:
                back = (symbol << 2) + ((buf >> n) & 3) + 1
                buf >>= n + 2
                count -= n + 2
            else:
                back = (symbol << far) + ((buf >> n) & far_mask) + 1
                buf >>= n + far
                count -= n + far
            start = len(out) - back
            if start < 0:
                raise Bad("is damaged (a copy from before its start)")
            if back >= length:
                out += out[start:start + length]
            else:                   # the copy runs into itself: the last bytes again and again
                piece = out[start:]
                out += (piece * (length // back + 1))[:length]
    except TypeError:
        raise Bad("is damaged (no such code)") from None
    if count < 0 or len(out) != size:
        raise Bad("ends early or is damaged")
    return out


class Archive:
    def __init__(self, path):
        self.path = path
        self.size = os.path.getsize(path)
        with open(path, "rb") as f:
            head = f.read(51)
            if len(head) < 51 or head[:8] != SIGNATURE:
                raise Bad("is not an InstallShield 3 archive")
            toc, = struct.unpack_from("<I", head, 41)
            folders, = struct.unpack_from("<H", head, 49)
            if not 51 <= toc < self.size:
                raise Bad("is cut off (its table is not in it)")
            f.seek(toc)
            t = f.read()
        self.files = []             # (path with \, size, packed size, place, attributes, in several volumes)
        try:
            p = 0
            counts = []
            for _ in range(folders):
                files, entry, n = struct.unpack_from("<HHH", t, p)
                if entry < 6 + n:
                    raise Bad("has a table that cannot be read")
                counts.append((t[p + 6:p + 6 + n].decode("latin-1"), files))
                p += entry
            for folder, files in counts:
                for _ in range(files):
                    size, packed, place = struct.unpack_from("<III", t, p + 3)
                    entry, attributes, split = struct.unpack_from("<HBB", t, p + 23)
                    n = t[p + 29]
                    if entry < 30 + n or len(t) < p + 30 + n:
                        raise Bad("has a table that cannot be read")
                    name = t[p + 30:p + 30 + n].decode("latin-1")
                    self.files.append(((folder + "\\" + name) if folder else name, size, packed, place,
                                       attributes, split))
                    p += entry
        except (struct.error, IndexError):
            raise Bad("has a table that cannot be read") from None

    def chosen(self, patterns):
        patterns = [x.upper() for x in patterns]
        for entry in self.files:
            name = entry[0].split("\\")[-1].upper()
            if not name or name in (".", "..") or "/" in name or ":" in name:
                continue
            if not patterns or any(fnmatch.fnmatchcase(name, x) for x in patterns):
                yield (name,) + entry

    def read(self, entry, tick=None):
        _, _, size, packed, place, attributes, split = entry
        if split:
            raise Bad("is one of several volumes, which this does not read")
        if place + packed > self.size:
            raise Bad("is cut off")
        with open(self.path, "rb") as f:
            f.seek(place)
            data = f.read(packed)
        if attributes & 0x10:
            if len(data) != size:
                raise Bad("is cut off")
            return data
        return explode(data, size, tick)


def lines_of(size):
    return (size >> 20) + 1


def main(argv):
    if len(argv) < 3 or argv[1] not in ("list", "lines", "extract") or (argv[1] == "extract" and len(argv) < 4):
        print(__doc__.split("\n\n")[1])
        return 2
    archive = argv[2]
    what = os.path.basename(archive)
    try:
        a = Archive(archive)
        if argv[1] == "list":
            for entry in a.chosen(argv[3:]):
                print(entry[2], entry[1])
            return 0
        if argv[1] == "lines":
            print(sum(lines_of(entry[2]) for entry in a.chosen(argv[3:])))
            return 0
        folder = argv[3]
        os.makedirs(folder, exist_ok=True)
        for entry in a.chosen(argv[4:]):
            name, size = entry[0], entry[2]
            what = "%s in %s" % (name, os.path.basename(archive))
            said = [0]

            def tick(made, name=name, size=size, said=said):
                while said[0] < made >> 20 and said[0] < size >> 20:
                    said[0] += 1
                    print("%s (%d of %d MB)" % (name, said[0], size >> 20), flush=True)

            data = a.read(entry, tick)
            tick(size)
            part = os.path.join(folder, name + ".part")
            with open(part, "wb") as f:
                f.write(data)
            os.replace(part, os.path.join(folder, name))
            print(name, flush=True)
        return 0
    except Bad as e:
        print("%s %s" % (what, e))
        return 1
    except OSError as e:
        print("%s: %s" % (what, e.strerror or e))
        return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
