#!/usr/bin/env python3
"""dataz_make.py ARCHIVE NAME=SIZE[:packed] ... - a test's stand-in for a CD's data.z: an InstallShield 3 archive
of made-up files (no game data). A file's bytes are its name again and again up to SIZE; "FOLDER\\NAME" puts it in
a folder. As it is (stored), or with ":packed" in PKWARE's format as a row of bytes each coded by itself with a
copy at its end, which dataz.py has to explode. A stored file of a megabyte and more is a hole in the archive
(zeros)."""
import struct
import sys


def content(name, size):
    seed = name.encode()
    data = (seed * (size // len(seed) + 1))[:size]
    return data[:-3] + data[-6:-3] if size >= 6 else data     # its last three bytes are the three before them


def implode(data):
    """Bytes as they are (a 0 bit, the byte), the last three once more as a copy (length 3, distance 3) where there
    are that many, the end code: a stream dataz.py reads back as data."""
    copy = len(data) >= 6 and data[-3:] == data[-6:-3]
    body = data[:-3] if copy else data
    bits = count = 0
    out = bytearray((0, 6))

    def put(value, n):
        nonlocal bits, count
        bits |= value << count
        count += n
        while count >= 8:
            out.append(bits & 255)
            bits >>= 8
            count -= 8

    for b in body:
        put(b << 1, 9)
    if copy:
        # the flag; length 3 is the first length code (two 1 bits); distance 3: the first distance code (two 1
        # bits) and six more bits holding 2
        put(1, 1)
        put(3, 2)
        put(3, 2)
        put(2, 6)
    put(1, 1)           # the end: the last length code (seven 0 bits) with all eight extra bits
    put(0, 7)
    put(255, 8)
    put(0, 7)
    return bytes(out)


def main(argv):
    path, members = argv[1], []
    for a in argv[2:]:
        name, _, size = a.partition("=")
        size, _, how = size.partition(":")
        members.append((name, int(size), how == "packed"))
    folders = []
    for name, _, _ in members:
        folder = name.rpartition("\\")[0]
        if folder not in folders:
            folders.append(folder)
    with open(path, "wb") as f:
        f.seek(51)
        entries = {folder: [] for folder in folders}
        for index, (name, size, packed) in enumerate(members):
            place = f.tell()
            if packed:
                data = implode(content(name, size))
                f.write(data)
                stored = len(data)
            elif size >= 1 << 20:
                f.seek(size, 1)
                stored = size
            else:
                f.write(content(name, size))
                stored = size
            folder, _, base = name.rpartition("\\")
            base = base.encode()
            entries[folder].append(struct.pack("<BHIIIIIHBBBBB", 1, index, size, stored, place, 0, 0, 30 + len(base),
                                               0x20 if packed else 0x30, 0, 0, 1, len(base)) + base)
        toc = f.tell()
        for folder in folders:
            name = folder.encode()
            f.write(struct.pack("<HHH", len(entries[folder]), 6 + len(name), len(name)) + name)
        for folder in folders:
            for entry in entries[folder]:
                f.write(entry)
        f.seek(0)
        f.write(bytes((0x13, 0x5D, 0x65, 0x8C, 0x3A, 0x01, 0x02, 0x00)) +
                struct.pack("<HHHIIIIBBBIIIIH", 0, 0, len(members), 0, toc - 51, sum(m[1] for m in members), 0, 1, 1,
                            0, 0, 0, toc, 0, len(folders)))


if __name__ == "__main__":
    main(sys.argv)
