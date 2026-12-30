# Motion tracks

Every version has its own animation payload. Versions 01–05 have four head poses, 06 has three standing poses and 07–39 each contain 1,240 samples of the full performance. The same C++ generator can therefore accompany different motion. Version 39 shares the motion of version 38.

## Read a track

Run these commands from the repository root with NumPy installed. No GPU is needed.

```sh
python3 tools/tracks.py verify
python3 tools/tracks.py extract 39 --out build/39/motion.bin
```

The first command verifies all 39 tracks. The second writes only the animation bytes and prints the eight header values. The [Python reader](../tools/tracks.py) returns both directly.

```python
import numpy as np
from tools.tracks import motion

header, data = motion(39)
magic, fmt, vertices, triangles, strands, joints, frames, extra = header

assert fmt == 2
bind = np.frombuffer(data, "<f4", count=joints * 4).reshape(joints, 4)
keys = np.frombuffer(data, "<f4", count=frames * joints * 7,
                     offset=joints * 16).reshape(frames, joints, 7)
print(keys[750, 8])  # Local translation and quaternion of the skull
```

Frame numbers start at zero. On the full tracks, frame 0 starts at 0 seconds and frame 1 at 0.066 seconds. Each subsequent frame lasts 0.040 seconds. Frame 750 begins at 30.026 seconds and the final frame ends at 49.626 seconds.

## Binary layout

The header describes the original viewer packet and uses eight unsigned little-endian 32-bit integers. The first field is `0x466f7833`. The three geometry counts describe the released mesh and groom. They are metadata here. The bytes returned by `motion` begin directly with the animation, with no geometry or header prefixed. All animation values are little-endian 32-bit floats. Positions use centimetres.

| Versions | Format | Layout before the extra channels |
| --- | --- | --- |
| 01–11 | 1 | A row-major 3 × 4 skinning matrix for each joint in each frame, ordered by frame then joint. Each maps a rest-space point into its posed position. |
| 12–39 | 2 | One rest position `(x, y, z)` and parent index per joint, followed by local `(tx, ty, tz, qx, qy, qz, qw)` for each frame and joint. A root has parent −1. |

For format 2, the parents precede their children. Interpolate local translations and unit quaternions, compose each joint with its parent, then subtract the rotated rest position from the world translation to form a skinning matrix.

The final header field counts extra **bytes**. They hold one row per frame. Versions 01–06 have none. Versions 07–10 have body and head focus points. Versions 11–30 add four ground heights. Versions 31–39 also have four paw load controls. Both sets use front left, front right, hind left, hind right order.

## Storage

Keep [index.json](index.json) and the numbered files together. The reader follows each entry’s `base` until it reaches an independent track. It decompresses the XZ data, undoes a byte transpose across frames and adds the base’s overlapping 32-bit words modulo 2³². This restores the original float bit patterns without rounding. Each SHA-256 covers the 32-byte header followed by the uncompressed animation bytes. The geometry and source footage are outside these files.
