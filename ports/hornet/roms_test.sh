#!/bin/bash
# roms.py on a made-up set: the three ways an image is made, a merged zip's folders, ROMs in two zips, a missing ROM,
# images that are there already, and the default memory from eeprom/
set -eu
cd "$(dirname "$0")"
python3 -B - <<'END'
import binascii, contextlib, io, os, sys, tempfile, zipfile
sys.path.insert(0, ".")
import roms

def crc(b):
    return binascii.crc32(b)

hi, lo, words, one, two = b"\x01\x02\x03\x04", b"\x11\x12\x13\x14", b"\x21\x22\x23\x24", b"one", b"two"
roms.SETS = {"test": {
    "pairs.bin": (12, "pairs", (("hi", crc(hi)), ("lo", crc(lo)))),
    "words.bin": (4, "words", (("words", crc(words)),)),
    "nvram.bin": (4, "eeprom", "test.eeprom"),
    "plain.bin": (6, "plain", (("one", crc(one)), ("two", crc(two)))),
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

with tempfile.TemporaryDirectory() as d, tempfile.TemporaryDirectory() as roms.EEPROM:
    default = os.path.join(roms.EEPROM, "test.eeprom")
    with zipfile.ZipFile(os.path.join(d, "a.zip"), "w") as z:
        z.writestr("clone/any name", hi)
        z.writestr("lo", lo)
        z.writestr("one", one)
    status, lines = run(d)
    assert status == 1 and lines == ["expect 4", "MAME's test set is not complete: words, two missing"], lines
    assert os.listdir(d) == ["a.zip"]
    with zipfile.ZipFile(os.path.join(d, "B.ZIP"), "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("words", words)
        z.writestr("two", two)
    with open(os.path.join(d, "c.zip"), "wb") as f:
        f.write(b"no zip")
    # without its file, or with a short one, nothing is made
    before = sorted(os.listdir(d))
    status, lines = run(d)
    assert status == 1 and lines[0] == "expect 4" and lines[1].startswith(default + " cannot be read"), lines
    with open(default, "wb") as f:
        f.write(b"mem")
    status, lines = run(d)
    assert status == 1 and lines[1].startswith(default + " is damaged (3 bytes, not 4)"), lines
    assert sorted(os.listdir(d)) == before
    with open(default, "wb") as f:
        f.write(b"memo")
    status, lines = run(d)
    assert status == 0 and lines == ["expect 4", "pairs.bin", "words.bin", "nvram.bin", "plain.bin"], lines
    assert read("nvram.bin") == b"memo"
    assert read("pairs.bin") == b"\x02\x01\x12\x11\x04\x03\x14\x13" + bytes(4)
    assert read("words.bin") == b"\x22\x21\x24\x23"
    assert read("plain.bin") == b"onetwo"
    assert run(d) == (0, ["expect 0"])
    # only the image that is gone is made, and the others stay
    with open(os.path.join(d, "words.bin"), "wb") as f:
        f.write(b"mine")
    os.remove(os.path.join(d, "plain.bin"))
    for name in ("nvram.bin", "nvram.sav"):
        with open(os.path.join(d, name), "wb") as f:
            f.write(b"kept")
    assert run(d) == (0, ["expect 1", "plain.bin"])
    assert read("words.bin") == b"mine" and read("nvram.bin") == read("nvram.sav") == b"kept"
print("roms: ok")
END
