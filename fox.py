#!/usr/bin/env python3
"""Build or run any London Fox generation from a source checkout."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

ROOT = Path(__file__).resolve().parent
TOOLS = ROOT / "tools"
BUILD = ROOT / "build"
DATA = ROOT / "study"


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8"))


def weight_data(key):
    """Reassemble the calibrated per-vertex skin weights for one generation."""
    directory = DATA / "weights"
    records = read_json(directory / "index.json")
    chain = []
    while key is not None:
        if key in chain or key not in records:
            raise ValueError("Invalid skin weight index")
        chain.append(key)
        key = records[key]["base"]

    previous = 0
    for key in reversed(chain):
        record = records[key]
        planes = zlib.decompress((directory / f"{key}.zlib").read_bytes())
        if len(planes) != record["bytes"] or (len(planes) - 16) % 32:
            raise ValueError(f"Unexpected skin data size for {key}")
        # The 16-byte header is followed by 32 columns of corresponding
        # bytes from each vertex. A delta uses its parent's exact bits.
        rows = (len(planes) - 16) // 32
        delta = bytearray(planes)
        for i in range(32):
            start = 16 + rows * i
            delta[16 + i::32] = planes[start:start + rows]
        previous ^= int.from_bytes(delta, "little")
        data = previous.to_bytes(len(delta), "little")
        if hashlib.sha256(data).hexdigest() != record["sha256"]:
            raise ValueError(f"Skin integrity check failed for {key}")
    return data


def compiler_flags():
    if shutil.which("pkg-config"):
        pc = subprocess.run(["pkg-config", "--cflags", "--libs", "libpng"],
                            stdout=subprocess.PIPE, text=True, check=False)
        if pc.returncode == 0:
            return shlex.split(pc.stdout)
    # Some systems ship libpng in a standard location without pkg-config.
    return ["-lpng"]


def compile_source(model, destination, portrait=False):
    """Recompile if an input, compiler flag or header changes."""
    number = model["number"]
    src = ROOT / "versions" / f"{number:02}" / "src"
    source = TOOLS / "portrait.cpp" if portrait else src / "fox.cpp"
    output = destination / ("portrait" if portrait else "fox")
    options = shlex.split(os.environ.get("CXX", "c++"))
    options.extend(["-std=c++17", "-O3", "-ffast-math", "-include", str(TOOLS / "standard.hpp")])
    if portrait and number == 1:
        options.append("-DBARE_SCULPT")
    elif portrait and number >= 3:
        options.append("-DPALETTE")
    options += ["-I", str(src), str(source), "-o", str(output), *compiler_flags()]
    stamp = output.with_suffix(".sha256")
    inputs = [source, TOOLS / "standard.hpp", *sorted(src.rglob("*.hpp"))]
    if portrait:
        inputs.append(TOOLS / "archive.hpp")
    signature = hashlib.sha256(json.dumps(options).encode())
    for file in inputs:
        signature.update(hashlib.sha256(file.read_bytes()).digest())
    if output.is_file() and stamp.exists() and stamp.read_text().strip() == signature.hexdigest():
        return output
    print(f"Compiling {source.relative_to(ROOT)}", flush=True)
    subprocess.run(options, check=True)
    stamp.write_text(signature.hexdigest() + "\n")
    return output


def verify_raw(path):
    with path.open("rb") as stream:
        magic, fmt, v, t, h, j, a, b = struct.unpack("<8I", stream.read(32))
    if (magic, fmt, a, b) != (0x464F5833, 1, 19, 25):
        raise ValueError("Unexpected mesh format")
    if path.stat().st_size != 32 + 4 * (a * v + 3 * t + b * h):
        raise ValueError("Incomplete mesh. Check free space.")
    return v, t, h, j


def generate(model, action):
    if sys.byteorder != "little":
        raise ValueError("The native data format requires a little-endian system")
    n, density = model["number"], str(model["density"])
    folder = BUILD / f"{n:02}"
    folder.mkdir(parents=True, exist_ok=True)
    head = model["type"] == "head"
    portrait = head and action in ("model", "view")
    binary = compile_source(model, folder, portrait)
    if action == "build":
        print(binary)
        return
    # Use a fresh directory because the historical programs write relative
    # paths. Promote complete outputs only after successful execution.
    with tempfile.TemporaryDirectory(dir=folder) as temporary:
        scratch = Path(temporary)
        work = scratch / "work"
        work.mkdir()
        (scratch / "study").mkdir()
        shutil.copyfile(DATA / "observations.png", scratch / "study/observations.png")
        env = os.environ.copy()
        env.pop("FOX_WEIGHTS", None)
        if model["weights"]:
            skin = scratch / "tissue.bin"
            skin.write_bytes(weight_data(model["weights"]))
            env["FOX_WEIGHTS"] = str(skin)
        for var, path in (("DYE", "dye.bin"), ("IMPRINT", "reflectance.bin"),
                          ("BROW", "frost26.bin"), ("LOFT", "loft.bin")):
            env["FOX_" + var] = str(DATA / path)

        if portrait:
            args = [model["milestone"][:3], density]
            raw = scratch / "mesh.raw"
        elif head:
            args = [density]
            raw = None
        else:
            args = ["study" if action == "render" else "export", density]
            raw = work / "model.raw"
        subprocess.run([binary, *args], cwd=scratch, env=env, check=True)
        if raw is not None:
            v, t, h, j = verify_raw(raw)
            print(f"{v:,} vertices, {t:,} faces, {h:,} strands, {j} joints")
            raw.replace(folder / "model.raw")
            Path(str(raw) + ".charts.csv").replace(folder / "model.raw.charts.csv")
            if portrait:
                (scratch / "poses.raw").replace(folder / "poses.raw")
            print(folder / "model.raw", flush=True)
        if action == "render":
            images = sorted(work.glob("*.png"))
            if len(images) != 4:
                raise ValueError("The native renderer did not produce four PNG images")
            (folder / "work").mkdir(exist_ok=True)
            for path in sorted(work.iterdir()):
                target = folder / "work" / path.name
                path.replace(target)
                print(target)
    if action == "view":
        subprocess.run([sys.executable, TOOLS / "preview.py", str(n)], cwd=ROOT, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("list", "build", "render", "model", "view"),
                        help="List checkpoints, compile, make PNGs, export raw geometry or open a WebGPU build")
    parser.add_argument("version", type=int, nargs="?", help="Version 1–39, default 39")
    args = parser.parse_args()
    catalog = read_json(ROOT / "catalog.json")
    if args.action == "list":
        if args.version is not None:
            parser.error("list shows all versions and takes no version number")
        for item in catalog:
            print(f"{item['number']:02}  {item['name']:<17}  {item['desc']}")
        return
    number = len(catalog) if args.version is None else args.version
    if not 1 <= number <= len(catalog):
        parser.error(f"Choose a version from 1 to {len(catalog)}")
    generate(catalog[number - 1], args.action)


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        sys.exit(f"{error.cmd[0]} failed (exit {error.returncode})")
    except (OSError, ValueError, zlib.error, struct.error) as error:
        sys.exit(f"London Fox — {error}")
