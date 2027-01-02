#!/bin/bash
# Exercise the importer with made-up files only. No disc data or network.
set -eu
cd "$(dirname "$0")"
python3 - <<'PY'
import hashlib
from pathlib import Path
import runpy
from tempfile import TemporaryDirectory
import zipfile

module = runpy.run_path("prepare-disc.py")
prepare = module["prepare"]
assets = {"enemies.txt": b"text", "levels/test/test.mxv": b"map",
          "levels/test/test.nme": b"enemy", "textures/default.bmp": b"image"}
digest = hashlib.sha256()
for name, payload in sorted(assets.items()):
    digest.update(name.encode() + b"\0" + hashlib.sha256(payload).digest())
prepare.__globals__["DATA_SHA"] = digest.hexdigest()

with TemporaryDirectory() as tmp:
    root = Path(tmp)
    folder = root / "PC" / "DATA"
    archive = root / "PC.ZIP"
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
        for name, payload in {**assets, "extra.exe": b"skip"}.items():
            path = folder / name.upper()
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(payload)
            z.write(path, path.relative_to(root))

    for index, source in enumerate([folder, folder.parent, archive]):
        dest = root / str(index)
        prepare(source, dest)
        assert (dest / "data/levels/mission.dat").read_bytes() == b"test\n"
        assert (dest / "forsaken-us.id").stat().st_size == 65
        assert not (dest / "data/extra.exe").exists()
        for name, payload in assets.items():
            assert (dest / "data" / name).read_bytes() == payload

    for name in ("archive", "folder"):
        base = root / name
        stage = base / "incoming"
        stage.mkdir(parents=True)
        if name == "archive":
            (stage / "Forsaken.zip").write_bytes(archive.read_bytes())
        else:
            import shutil
            shutil.copytree(folder, stage / "data")
        (base / "pilots").mkdir()
        (base / "pilots/player.txt").write_bytes(b"saved")
        prepare(stage, base, install=True)
        assert (base / "data/levels/mission.dat").read_bytes() == b"test\n"
        assert (base / "pilots/player.txt").read_bytes() == b"saved"
        try:
            prepare(stage, base, install=True)
        except ValueError:
            pass
        else:
            raise AssertionError("overwrote installed data")

    def reject(source):
        dest = root / "rejected"
        try:
            prepare(source, dest)
        except ValueError:
            assert not dest.exists()
        else:
            raise AssertionError("invalid input accepted")

    (folder / "LEVELS/TEST/TEST.MXV").unlink()
    reject(folder)
    for name in ("../outside", "C:/outside", "pc/data/ENEMIES.txt"):
        with zipfile.ZipFile(archive, "w") as z:
            z.writestr("PC/Data/enemies.txt", b"text")
            z.writestr(name, b"invalid")
        reject(archive)
    assert not (root / "outside").exists()

print("Forsaken PC directory, ZIP and invalid input checks passed")
PY
