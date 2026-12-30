"""Read London Fox animation independently of the C++ mesh and the viewer."""
import argparse
import hashlib
import json
import lzma
from pathlib import Path
import struct

import numpy as np


DIRECTORY = Path(__file__).resolve().parents[1] / "tracks"


def _metadata():
    records = json.loads((DIRECTORY / "index.json").read_text(encoding="utf-8"))
    return {item["number"]: item for item in records}


def _decode(record, parent):
    """Undo byte planes, then recover each float's original bit pattern."""
    header = record["header"]
    magic, fmt, _, _, _, joints, frames, extra = header
    if magic != 0x466F7833 or fmt not in (1, 2):
        raise ValueError("Unknown track format")
    prefix = joints * 16 if fmt == 2 else 0
    width = joints * (28 if fmt == 2 else 48)
    end = prefix + width * frames
    path = DIRECTORY / f"{record['number']:02}.xz"
    packed = lzma.decompress(path.read_bytes())
    if len(packed) != end + extra:
        raise ValueError(f"Unexpected size of {path.name}")
    raw = np.frombuffer(packed, np.uint8)
    frame_bytes = raw[prefix:end].reshape(width, frames).T.copy()
    body = np.concatenate((raw[:prefix], frame_bytes.ravel(), raw[end:]))
    words = body.view("<u4")
    if parent is not None:
        old = np.frombuffer(parent, "<u4")
        n = min(len(old), len(words))
        words[:n] += old[:n]
    checksum = hashlib.sha256(struct.pack("<8I", *header))
    checksum.update(body)
    if checksum.hexdigest() != record["sha256"]:
        raise ValueError(f"Integrity check failed for {path.name}")
    return body.tobytes()


def motion(number):
    """Return an eight-integer Studio header and the uncompressed motion bytes."""
    records = _metadata()
    if number not in records:
        raise ValueError("Choose a version from 1 to 39")
    chain = []
    key = number
    while key is not None:
        if key in chain:
            raise ValueError("Cyclic track dependency")
        chain.append(key)
        key = records[key]["base"]
    data = None
    for key in reversed(chain):
        data = _decode(records[key], data)
    return records[number]["header"], data


def verify():
    records = _metadata()
    if sorted(records) != list(range(1, 40)):
        raise ValueError("Expected tracks 01 through 39")
    total = 0
    previous = None
    for key in sorted(records, reverse=True):
        item = records[key]
        base = item["base"]
        if base is not None and base != key + 1:
            raise ValueError(f"Wrong parent for {key:02}")
        previous = _decode(item, None if base is None else previous)
        total += len(previous)
    print(f"Verified {len(records)} tracks ({total:,} uncompressed bytes)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("verify", help="Check all 39 tracks")
    extract = sub.add_parser("extract", help="Write an uncompressed animation tail")
    extract.add_argument("version", type=int, choices=range(1, 40), metavar="VERSION")
    extract.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    if args.command == "verify":
        verify()
    else:
        header, data = motion(args.version)
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_bytes(data)
        print(f"{args.out} ({len(data):,} bytes)  Studio header {header}")


if __name__ == "__main__":
    main()
