#!/bin/bash
# roms.py on a made-up set: every way an image's part is made, a merged zip's folders, ROMs in two zips, a missing ROM,
# and images that are there already
set -eu
cd "$(dirname "$0")"
python3 -B - <<'END'
import binascii, contextlib, io, os, sys, tempfile, zipfile
sys.path.insert(0, ".")
import roms

def crc(b):
    return binascii.crc32(b)

def rom(name, data):
    data_of[name] = data
    return name, crc(data)

data_of = {}
roms.STEP = 10
roms.SETS = {"test": {
    "small.bin": [(6, "upper", (rom("up", b"up"),)), (4, "turned", (rom("turned", b"\x01\x02\x03\x04"),))],
    "video.bin": [(8, "by1x2", (rom("b0", b"ace"), rom("b1", b"bdf"))),
                  (8, "by1x4", (rom("c0", b"15"), rom("c1", b"26"), rom("c2", b"37"), rom("c3", b"48"))),
                  (6, "by2x3", (rom("h0", b"AB"), rom("h1", b"CD"), rom("h2", b"EF"))),
                  (3, "plain", (rom("p0", b"x"), rom("p1", b"y")))],
    "prg.bin": [(12, "prg", (rom("hi", b"\x02\x01\x06\x05"), rom("lo", b"\x04\x03\x08\x07")))],
}}

def run(folder):
    sys.argv = ["roms.py", "test", folder]
    out, status = io.StringIO(), 0
    with contextlib.redirect_stdout(out):
        try:
            roms.main()
        except SystemExit as e:
            status = e.code
    return status, out.getvalue().split("\n")[:-1]

def read(name):
    with open(os.path.join(d, name), "rb") as f:
        return f.read()

def pack(name, names):
    with zipfile.ZipFile(os.path.join(d, name), "w", zipfile.ZIP_DEFLATED) as z:
        for n in names:
            z.writestr("clone/" + n + " as named here", data_of[n])

with tempfile.TemporaryDirectory() as d:
    names = list(data_of)
    pack("a.zip", names[2:])
    status, lines = run(d)
    assert status == 1 and lines == ["expect 6", "MAME's test set is not complete: up, turned missing"], lines
    assert os.listdir(d) == ["a.zip"]
    pack("BIOS.ZIP", names[:2])
    status, lines = run(d)
    assert status == 0 and lines == ["expect 6", "small.bin 1/1", "video.bin 1/3", "video.bin 2/3", "video.bin 3/3",
                                     "prg.bin 1/2", "prg.bin 2/2"], lines
    assert read("small.bin") == b"\0\0\0\0up\x04\x03\x02\x01"
    assert read("video.bin") == b"abcdef\0\0" + b"12345678" + b"ABCDEF" + b"xy\0"
    assert read("prg.bin") == bytes(range(1, 9)) + bytes(4)
    assert run(d) == (0, ["expect 0"])
    # only the image that is gone is made, and the others stay
    with open(os.path.join(d, "small.bin"), "wb") as f:
        f.write(b"0123456789")
    os.remove(os.path.join(d, "prg.bin"))
    assert run(d) == (0, ["expect 2", "prg.bin 1/2", "prg.bin 2/2"])
    assert read("small.bin") == b"0123456789"
print("roms: ok")
END
