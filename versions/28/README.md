# 28 · Rowan

[← 27](../27/README.md) · [All versions](../README.md) · [29 →](../29/README.md)

The nose sits closer to the skull and the ridge of the muzzle rises slightly. Look at the profile near frame 750 and the two white locks at the end of the tail.

| [![Rowan, body](../../docs/gallery/28.webp)](../../docs/gallery/28.webp) | [![Rowan, face](../../docs/gallery/28-face.webp)](../../docs/gallery/28-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `rostrum.hpp`](src/rostrum.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,176,659 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 28
python3 fox.py view 28
```

The first writes four native PNGs in `build/28/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/28/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`brush28.hpp`](src/brush28.hpp) · [`rostrum.hpp`](src/rostrum.hpp)
- **Modified** [`fox.cpp`](src/fox.cpp) · [`ocular.hpp`](src/ocular.hpp) · [`pinnae.hpp`](src/pinnae.hpp)
