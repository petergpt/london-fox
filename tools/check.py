#!/usr/bin/env python3
"""Verify the archived C++ and fitted inputs, optionally rebuilding a model packet."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]


def read_json(name):
    return json.loads((ROOT / name).read_text(encoding="utf-8"))


def verify_inputs():
    recorded = set()
    for line in (ROOT / "tools/inputs.sha256").read_text(encoding="utf-8").splitlines():
        expected, name = line.split("  ", 1)
        path = ROOT / name
        if name in recorded or path.resolve().relative_to(ROOT).as_posix() != name:
            raise ValueError(f"Unexpected manifest entry {name}")
        recorded.add(name)
        if sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f"File changed: {name}")

    models = read_json("catalog.json")
    tracks = read_json("tracks/index.json")
    weights = read_json("study/weights/index.json")
    if len(models) != 39 or len(tracks) != len(models):
        raise ValueError("Expected 39 versions and matching motion entries")
    for number, (model, track) in enumerate(zip(models, tracks), 1):
        counts = [model[key] for key in ("vertices", "faces", "strands", "bones", "count")]
        if (model["number"] != number or track["number"] != number
                or track["header"][2:7] != counts):
            raise ValueError(f"Motion and model differ for version {number}")
        for name in (f"versions/{number:02}/src/fox.cpp", f"tracks/{number:02}.xz"):
            if name not in recorded:
                raise ValueError(f"Missing {name} in the manifest")
        key = model["weights"]
        if key and (key not in weights or f"study/weights/{key}.zlib" not in recorded):
            raise ValueError(f"Missing skin weights for version {number}")
    print(f"Verified {len(recorded):,} source and data files across {len(models)} versions")


def verify_model(number):
    raw = ROOT / f"build/{number:02}/model.raw"
    if not raw.exists():
        raise ValueError(f"First run python3 fox.py model {number}")
    try:
        from preview import packet
    except ModuleNotFoundError as error:
        raise ValueError("Install NumPy as described in docs/build.md") from error
    model = read_json("catalog.json")[number - 1]
    reference = read_json("tools/studio.json")[f"{number:02}"]
    header, digest, _ = packet(model, raw)
    print(f"{model['name']} · {header[4]:,} strands · {header[6]:,} frames")
    print(f"Packed model SHA-256 {digest}")
    if digest != reference:
        raise ValueError(f"Reference SHA-256 {reference}\nSee docs/verification.md for platform differences")
    print("Exact match to the reference model and motion")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--model", type=int, metavar="N",
                        help="check a generated model against its reference instead (requires NumPy)")
    args = parser.parse_args()
    if args.model is None:
        verify_inputs()
    elif 1 <= args.model <= 39:
        verify_model(args.model)
    else:
        parser.error("Use a version from 1 through 39")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError) as error:
        sys.exit(f"Check failed: {error}")
