# 31 · Willow

[← 30](../30/README.md) · [All versions](../README.md) · [32 →](../32/README.md)

A fine layer of down fills the transition from the brow to the bridge. Each root sits on the surface, so the hairs remain visible from a side view.

| [![Willow, body](../../docs/gallery/31.webp)](../../docs/gallery/31.webp) | [![Willow, face](../../docs/gallery/31-face.webp)](../../docs/gallery/31-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `down31.hpp`](src/down31.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 300,217 | 585,524 | 1,245,560 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 31
python3 fox.py view 31
```

The first writes four native PNGs in `build/31/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/31/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`down31.hpp`](src/down31.hpp) · [`load31.hpp`](src/load31.hpp) · [`vibrissa31.hpp`](src/vibrissa31.hpp)
- **Modified** [`auricle29.hpp`](src/auricle29.hpp) · [`dental.hpp`](src/dental.hpp) · [`fox.cpp`](src/fox.cpp) · [`lip27.hpp`](src/lip27.hpp) · [`ocular.hpp`](src/ocular.hpp)
