#!/usr/bin/env python3
"""Prepare a Windows CD image, installed PC files or a ZIP of either."""
import argparse
import hashlib
import mmap
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import zipfile


# Hash just the logical sectors. A raw rip may also include a pregap, error
# correction bytes or trailing tracks. None of those are game files.
US_TRACK_SHA = "b333365388e993325a5c885259c0307c53382491925dbd3ad378458ad8b8e509"
ISO_BYTES = 188704768
ISO_SHA = "60be44834bd5c08dbfbcfb7242c426605ce30142d0a308ddf75414e2b666eab0"
CAB_SHA = "720c0571e4c2a5e48ae0d94c04919dbaa9328d4bac1b43d75fae9a41e3ab7fbe"
# Sorted lowercase relative paths and SHA-256 of each asset, before making lists.
DATA_SHA = "b21cc365310eb054f4c83580163ac98ac781b35895962fd461223f9d641c1d87"
DIRS = {"bgobjects", "levels", "models", "offsets", "pictures", "sound", "splash", "textures"}
EXTS = set("mx wav mxa cob bmp off pbs trg stp bsp mxv pic mis rtl bgo fx txt zon gf nod msg nme gol wat cam tel dmo".split())


class Progress:
    """Pinedra counts stdout lines. Report one per hundred assets."""
    def __init__(self, enabled):
        self.enabled = enabled
        self.count = 0

    def asset(self):
        self.count += 1
        if self.enabled and self.count % 100 == 0:
            print("Preparing", self.count, "files")


def import_image(stream, root, progress):
    # Never hold an entire disc in RAM on MiSTer. Stage logical sectors on
    # the game drive, then read only the files needed from the verified image.
    first = stream.read(168 * 2352)
    for width, offset in ((2048, 0), (2352, 16), (2352, 24)):
        for gap in (0, 150):
            pvd = (gap + 16) * width + offset
            if first[pvd:pvd + 6] != b"\x01CD001":
                continue
            stream.seek(gap * width)
            digest = hashlib.sha256()
            with tempfile.TemporaryFile(dir=root) as tmp:
                remaining = ISO_BYTES // 2048
                while remaining:
                    count = min(remaining, 256)
                    chunk = stream.read(count * width)
                    if len(chunk) != count * width:
                        return False
                    if width != 2048:
                        chunk = b"".join(chunk[i:i + 2048] for i in range(offset, len(chunk), width))
                    tmp.write(chunk)
                    digest.update(chunk)
                    remaining -= count
                if digest.hexdigest() != ISO_SHA:
                    return False
                tmp.flush()
                with mmap.mmap(tmp.fileno(), 0, access=mmap.ACCESS_READ) as iso:
                    extract_image(iso, root, progress)
                return True
    return False


def extract_image(iso, root, progress):
    # Only the verified Joliet image reaches this parser.
    def contents(record):
        start = int.from_bytes(record[2:6], "little") * 2048
        return iso[start:start + int.from_bytes(record[10:14], "little")]

    def walk(directory, prefix=""):
        i = 0
        while i < len(directory):
            if not directory[i]:
                i += 2048 - i % 2048
                continue
            entry = directory[i:i + directory[i]]
            i += len(entry)
            if entry[32] < 2:
                continue
            name = entry[33:33 + entry[32]].decode("utf-16be").split(";")[0].lower()
            if name in ("", ".", "..") or "/" in name or "\\" in name:
                raise ValueError(name)
            path = prefix + name
            if entry[25] & 2:
                walk(contents(entry), path + "/")
            elif path == "data1.cab" or path.startswith("data/levels/"):
                target = root / path if path == "data1.cab" else root / "core" / path
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(contents(entry))
                progress.asset()

    walk(contents(iso[18 * 2048 + 156:19 * 2048]))


def unpack_cab(root, install, progress):
    cab = root / "data1.cab"
    if hashlib.sha256(cab.read_bytes()).hexdigest() != CAB_SHA:
        raise ValueError("Unrecognised DATA1.CAB. Use the original US PC CD.")
    if install:
        helper = Path(__file__).resolve().with_name("unshield")
        cmd = [str(helper), "-d", str(root), "-L", "x", str(cab)]
        with subprocess.Popen(cmd, stdout=subprocess.PIPE) as child:
            for line in child.stdout:
                if b"extracting:" in line:
                    progress.asset()
            if child.wait():
                raise ValueError("Could not extract the US PC CD cabinet")
    elif shutil.which("unshield"):
        subprocess.run(["unshield", "-d", str(root), "-L", "x", str(cab)],
                       stdout=subprocess.DEVNULL, check=True)
    elif shutil.which("docker"):
        subprocess.run(["docker", "build", "-t", "forsaken-import", "-"], check=True,
                       input=b"FROM debian:bookworm-slim\nRUN apt-get update && apt-get install -y --no-install-recommends unshield\n")
        subprocess.run(["docker", "run", "--rm", "--network", "none", "-v", f"{root}:/out",
                        "forsaken-import", "unshield", "-d", "/out", "-L", "x", "/out/data1.cab"],
                       stdout=subprocess.DEVNULL, check=True)
    else:
        raise ValueError("Install unshield or Docker to unpack the PC CD.")

    # Some unshield versions place the two optional speech groups beside
    # Core rather than inside it. Move whole directories on the same drive.
    sound = root / "core/data/sound"
    for group, folder in (("bike_computer_speech", "bikecomp"), ("biker_speech", "biker")):
        src = root / group / "data/sound" / folder
        if src.is_dir() and not (sound / folder).exists():
            sound.mkdir(exist_ok=True)
            src.rename(sound / folder)


def import_files(entries, root, progress):
    # Only copy recognised assets into a private tree. Never extract an archive
    # wholesale or restore its links, executables, pilots or configuration.
    files = {}
    images = []
    for name, size, opener in entries:
        name = name.replace("\\", "/").lower()
        if name.startswith("/") or ".." in name.split("/") or ":" in name:
            raise ValueError("Unsafe archive path")
        if name.endswith((".bin", ".iso")) and size >= ISO_BYTES:
            images.append(opener)
        parts = name.split("/")
        if parts[-1] in ("enemies.txt", "data1.cab", "statsmessages.txt") or DIRS.intersection(parts[:-1]):
            if name in files:
                raise ValueError(f"Duplicate file: {name}")
            files[name] = (size, opener)

    if len(images) > 8:
        raise ValueError("Select a single PC disc image")
    for opener in images:
        with opener() as f:
            if import_image(f, root, progress):
                return

    roots = [p.removesuffix("enemies.txt") for p in files if p.split("/")[-1] == "enemies.txt"]
    prefixes = [prefix for prefix in roots if prefix + "textures/default.bmp" in files]
    cabs = [p for p in files if p.split("/")[-1] == "data1.cab"]
    if len(prefixes) == 1:
        prefix = prefixes[0]
    elif not prefixes and len(cabs) == 1:
        cab = cabs[0]
        prefix = cab[:-len("data1.cab")] + "data/"
        size, opener = files[cab]
        if size != 37540194:
            raise ValueError("Unrecognised DATA1.CAB")
        with opener() as f:
            (root / "data1.cab").write_bytes(f.read(size + 1))
    else:
        raise ValueError("Expected one US PC CD image or a complete PC Data folder including levels")

    total = 0
    for name, (size, opener) in files.items():
        if not name.startswith(prefix):
            continue
        rel = name[len(prefix):]
        if rel not in ("enemies.txt", "statsmessages.txt"):
            if rel.split("/")[0] not in DIRS or rel.split(".")[-1] not in EXTS:
                continue
        total += size
        if total > 128 * 1024**2 or size > 4 * 1024**2 or not re.fullmatch(r"[a-z0-9_&. -]+(?:/[a-z0-9_&. -]+)*", rel):
            raise ValueError(f"Unexpected PC asset: {rel}")
        target = root / "core/data" / rel
        target.parent.mkdir(parents=True, exist_ok=True)
        with opener() as f, target.open("xb") as out:
            payload = f.read(size + 1)
            if len(payload) != size:
                raise ValueError(f"Incorrect size: {rel}")
            out.write(payload)
        progress.asset()


def prepare(source, dest, install=False):
    if install:
        if (dest / "data").exists():
            raise ValueError("Existing data folder. Keep a backup and move it aside before reinstalling.")
        if not source.is_dir():
            raise ValueError("No incoming Forsaken files")
        choices = [p for p in source.iterdir() if p.is_dir() or p.suffix.lower() in (".zip", ".iso", ".bin")]
        if len(choices) != 1:
            raise ValueError("Keep just one Forsaken ZIP, image or Data folder in incoming/")
        source = choices[0]
    elif dest.exists() or dest.is_symlink():
        raise ValueError("Choose a new output directory")
    progress = Progress(install)
    with tempfile.TemporaryDirectory(dir=dest if install else dest.parent) as tmp:
        root = Path(tmp)
        if source.is_dir():
            import_files(((p.relative_to(source).as_posix(), p.stat().st_size, lambda p=p: p.open("rb"))
                          for p in source.rglob("*") if p.is_file() and not p.is_symlink()), root, progress)
        elif source.suffix.lower() == ".zip":
            with zipfile.ZipFile(source) as archive:
                import_files(((i.filename, i.file_size, lambda i=i: archive.open(i))
                              for i in archive.infolist() if not i.is_dir()), root, progress)
        else:
            with source.open("rb") as f:
                valid = import_image(f, root, progress)
            if not valid:
                raise ValueError("Unrecognised disc. Use the original US PC data track.")
        if (root / "data1.cab").is_file():
            unpack_cab(root, install, progress)
        if install:
            print("Verifying game files")
        progress.count = 0
        data = root / "core/data"
        digest = hashlib.sha256()
        for name in sorted(p.relative_to(data).as_posix() for p in data.rglob("*") if p.is_file()):
            digest.update(name.encode() + b"\0" + hashlib.sha256((data / name).read_bytes()).digest())
            progress.asset()
        if digest.hexdigest() != DATA_SHA:
            raise ValueError("PC files differ from the US CD. Include all original Data files and CD Data/Levels.")
        levels = data / "levels"
        maps = sorted(p.stem for p in levels.glob("*/*.mxv"))
        missions = [m for m in maps if (levels / m / (m + ".nme")).exists()]
        special = ["accworld", "probeworld", "endscene"]
        battle = [m for m in maps if m not in missions + special]
        lists = {"mission": missions, "battle": battle, "levels": missions + battle, "splash": special}
        for name, items in lists.items():
            (levels / (name + ".dat")).write_bytes(("\n".join(items) + "\n").encode())
        if install:
            data.rename(dest / "data")
            print("Forsaken is ready")
            return
        output = root / "forsaken-us"
        output.mkdir()
        shutil.move(data, output / "data")
        (output / "forsaken-us.id").write_bytes((US_TRACK_SHA + "\n").encode())
        output.rename(dest)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--install", action="store_true", help=argparse.SUPPRESS)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        prepare(args.source.resolve(), args.output.absolute(), args.install)
    except (ValueError, OSError, RuntimeError, zipfile.BadZipFile, subprocess.CalledProcessError) as error:
        parser.error(str(error))
    if not args.install:
        print(f"Copy {args.output} as a complete folder to /media/fat/pinedra/install/")
