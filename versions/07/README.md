# 07 · Motion

[← 06](../06/README.md) · [All versions](../README.md) · [08 →](../08/README.md)

The fox rises, bows, sniffs and turns through 1,240 timed samples. The native mesh and its movement are separate. The archive writer shows how the vertices carry joint weights.

| [![Motion, body](../../docs/gallery/07.webp)](../../docs/gallery/07.webp) | [![Motion, face](../../docs/gallery/07-face.webp)](../../docs/gallery/07-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `archive.hpp`](src/archive.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 130,162 | 247,552 | 968,178 | 61 | 1,240 |

The interactive viewer samples 430,000 of these strands to keep playback responsive.

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 7
python3 fox.py view 7
```

The first writes four native PNGs in `build/07/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/07/index.html` for WebGPU.

## C++ changes since the previous version

- **Modified** [`fox.cpp`](src/fox.cpp) · [`render.hpp`](src/render.hpp)
