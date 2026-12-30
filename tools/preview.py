"""Build an offline WebGPU page from the C++ geometry and a fitted track."""
import argparse
import base64
import hashlib
import html
import json
from pathlib import Path
import struct
import tempfile
import zlib

import numpy as np
from tracks import motion

ROOT = Path(__file__).resolve().parents[1]
PREVIEW = ROOT / "preview"
DATA = PREVIEW / "data"


def read_mesh(path):
    """Read FOX3 positions, triangles and quadratic guide data in centimetres."""
    with path.open("rb") as source:
        tag, revision, v, t, s, j, a, b = struct.unpack("<8I", source.read(32))
    if (tag, revision, a, b) != (0x464F5833, 1, 19, 25):
        raise ValueError("Unsupported C++ mesh header")
    if path.stat().st_size != 32 + v * 76 + t * 12 + s * 100:
        raise ValueError("Truncated C++ mesh")
    raw = np.memmap(path, dtype="u1", mode="r", offset=32)
    vertices = raw[:v * 76].view("<f4").reshape(v, 19)
    triangles = raw[v * 76:v * 76 + t * 12].view("<u4").reshape(t, 3)
    hairs = raw[v * 76 + t * 12:].view("<f4").reshape(s, 25)
    if np.max(triangles) >= v or not 1 <= j <= 256:
        raise ValueError("Invalid mesh topology")
    if not np.isfinite(vertices).all() or not np.isfinite(hairs).all():
        raise ValueError("Non-finite mesh coordinate")
    for joints in (vertices[:, 11:15], hairs[:, 17:21]):
        if np.max(joints, initial=0) >= j or np.min(joints, initial=0) < 0:
            raise ValueError("Joint index out of range")
    return vertices, triangles, hairs, j


def s16(out, start, values, scale):
    packed = np.rint(values * scale).clip(-32767, 32767).astype("<i2")
    out[:, start:start + 2 * values.shape[1]] = np.ascontiguousarray(packed).view("u1")


def u8(values):
    return np.rint(values).clip(0, 255).astype("u1")


def normal(values):
    return np.rint(values * 127).clip(-127, 127).astype("i1").view("u1")


def collar(values):
    # The shader normalizes its four inputs. Choose integer ratios with the
    # least error, allowing sums other than 255 at high-curvature seams.
    result = np.empty_like(values, dtype="u1")
    scales = np.arange(141, 710, dtype="f4")
    for start in range(0, len(values), 192):
        target = values[start:start + 192, None, :]
        trial = np.rint(target * scales[None, :, None])
        delta = trial / np.maximum(1.0, trial.sum(2, keepdims=True)) - target
        error = np.sum(delta * delta, axis=2)
        error[trial.max(2) > 255] = np.inf
        choice = error.argmin(1)
        result[start:start + len(choice)] = trial[np.arange(len(choice)), choice]
    return result


def skin(vertices, number):
    """24 bytes per vertex, including four bone indices and four weights."""
    p, j, weights = vertices[:, :3], vertices[:, 11:15], vertices[:, 15:]
    packed = np.zeros((len(vertices), 24), "u1")
    s16(packed, 0, p, 256)
    packed[:, 6:9] = normal(vertices[:, 3:6])
    packed[:, 9] = u8(vertices[:, 10])
    packed[:, 10:13] = u8(vertices[:, 6:9])
    packed[:, 13] = u8(vertices[:, 9] * 255)
    packed[:, 14:18] = u8(j)
    packed[:, 18:22] = u8(weights * 255)
    if number >= 17:
        # Keep a 5/5/6-bit fractional position to separate close surfaces.
        scaled = p * 256
        delta = np.rint((scaled - np.rint(scaled)) * np.array([30, 30, 62], "f4")).astype("i4")
        word = (delta[:, 0] & 31) | ((delta[:, 1] & 31) << 5) | ((delta[:, 2] & 63) << 10)
        packed[:, 22:] = word.astype("<u2").view("u1").reshape(-1, 2)
    if number >= 20:
        # Tongue edge joints should not change the combined axial weights.
        mask = ((j[:, 0] >= 9) & (j[:, 0] <= 11) & (j[:, 1] == j[:, 0] + 1)
                & (j[:, 3] >= 62) & (j[:, 3] <= 67))
        z = np.rint((weights[mask, 1] + weights[mask, 3]) * 255)
        pair = np.column_stack((255 - z, z))
        wing = np.minimum(packed[mask, 20:22], pair)
        packed[mask, 18:20] = pair - wing
        packed[mask, 20:22] = wing
    if number >= 38 and len(vertices) == 300217:
        rows = np.fromfile(DATA / "collar.u32", dtype="<u4")
        packed[rows, 18:22] = collar(weights[rows])
    return packed


def groom(hairs, model):
    """Pack 36 bytes per guide. Keep the recorded root selection stable."""
    rng = np.random.default_rng(6326)
    count = len(hairs)
    limit = model["strands"] if model["number"] in range(6, 12) else count
    if limit < count:
        order = rng.choice(count, limit, replace=False)
    else:
        end = count
        if model["number"] == 39:
            # New ear-rim hairs were appended after every previous guide.
            while end and 21 <= hairs[end - 1, 17] <= 24:
                end -= 1
        order = rng.permutation(end)
        if end < count:
            order = np.concatenate((order, end + rng.permutation(count - end)))
    packed = np.zeros((len(order), 36), "u1")
    density = float(model["density"]) or 1.0
    # Keep intermediate float arrays bounded even on million-hair coats.
    for start in range(0, len(order), 65536):
        rows = hairs[order[start:start + 65536]]
        if limit < count:
            rows[:, 15] *= (count / limit) ** .62
        out = packed[start:start + len(rows)]
        s16(out, 0, rows[:, :3], 256)
        s16(out, 6, rows[:, 3:6], 1024)
        s16(out, 12, rows[:, 6:9], 2048)
        s16(out, 18, rows[:, 15:16] * density ** (-.4), 16000)
        out[:, 20:23] = normal(rows[:, 9:12])
        out[:, 23] = u8(rows[:, 16] * 255)
        out[:, 24:27] = u8(rows[:, 12:15])
        out[:, 28:32] = u8(rows[:, 17:21])
        out[:, 32:] = u8(rows[:, 21:] * 255)
    return packed


def packet(model, raw):
    """Use the regenerated mesh counts so a modified groom can be viewed."""
    vertices, triangles, hairs, bones = read_mesh(raw)
    number = model["number"]
    header, animation = motion(number)
    if bones != header[5]:
        raise ValueError("The animation requires the original joint layout")
    v = skin(vertices, number)
    f = groom(hairs, model)
    header[2:5] = [len(v), len(triangles), len(f)]
    encoder = zlib.compressobj(level=3, wbits=31)
    digest = hashlib.sha256()
    payload = bytearray()
    for data in (struct.pack("<8I", *header), v, triangles, f, animation):
        digest.update(data)
        payload.extend(encoder.compress(data))
    payload.extend(encoder.flush())
    return header, digest.hexdigest(), payload


def script_value(value):
    return json.dumps(value, separators=(",", ":")).replace("<", "\\u003c")


def make_page(model, folder):
    header, digest, payload = packet(model, folder / "model.raw")
    meta = {k: model[k] for k in ("number", "name", "type", "animated")}
    meta.update(vertices=header[2], faces=header[3], strands=header[4],
                bones=header[5], count=header[6], digest=digest)
    title = f"London Fox · {model['number']:02} {model['name']}"
    text = lambda name: (PREVIEW / name).read_text(encoding="utf-8")
    encoded = lambda data: base64.b64encode(data).decode("ascii")
    data = {field: encoded((DATA / (field + ".gz")).read_bytes())
            for field in ("daylight", "response", "tint", "brow")}
    data["ground"] = encoded((DATA / "ground.f32").read_bytes())
    page = text("page.html").replace("{{title}}", html.escape(title))
    page = page.replace("{{icon}}", encoded((PREVIEW / "fox.svg").read_bytes()))
    page = page.replace("{{style}}", text("style.css"))
    code = [f"const model={script_value(meta)}",
            f"const volumes={script_value(data)}",
            f"const foxWGSL={script_value(text('groom.wgsl'))}"]
    code.extend(text(file) for file in ("pose.js", "renderer.js", "camera.js", "app.js"))
    before, after = page.replace("{{code}}", "\n".join(code)).split("{{packet}}")
    destination = folder / "index.html"
    # Write atomically so an interrupted build cannot spoil a working page.
    with tempfile.TemporaryDirectory(dir=folder) as tmp:
        part = Path(tmp) / "index.html"
        with part.open("wb") as output:
            output.write(before.encode())
            stride = 3 * 256 * 1024
            for i in range(0, len(payload), stride):
                output.write(base64.b64encode(payload[i:i + stride]))
            output.write(after.encode())
        part.replace(destination)
    print(f"{title} · {header[4]:,} strands · {header[6]:,} frames")
    print(f"Packed model SHA-256 {digest}")
    print(f"Open {destination} in a WebGPU browser.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("number", type=int, help="version number from 1 through 39")
    args = parser.parse_args()
    models = json.loads((ROOT / "catalog.json").read_text(encoding="utf-8"))
    by_id = {item["number"]: item for item in models}
    if args.number not in by_id:
        parser.error("Choose a version listed by python3 fox.py list")
    folder = ROOT / f"build/{args.number:02}"
    if not (folder / "model.raw").exists():
        parser.error(f"Run python3 fox.py view {args.number} to generate the C++ mesh first")
    make_page(by_id[args.number], folder)


if __name__ == "__main__":
    main()
