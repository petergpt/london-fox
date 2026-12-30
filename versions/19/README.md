# 19 · Poise

[← 18](../18/README.md) · [All versions](../README.md) · [20 →](../20/README.md)

Watch the first rise on bent legs and the tail swinging behind the turn. The lower leg adjustment runs after the skin and coat have been bound to the rig.

| [![Poise, body](../../docs/gallery/19.webp)](../../docs/gallery/19.webp) | [![Poise, face](../../docs/gallery/19-face.webp)](../../docs/gallery/19-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `shank.hpp`](src/shank.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,176,867 | 244 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 19
python3 fox.py view 19
```

The first writes four native PNGs in `build/19/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/19/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`shank.hpp`](src/shank.hpp)
- **Modified** [`fox.cpp`](src/fox.cpp) · [`pinnae.hpp`](src/pinnae.hpp) · [`tailbrush.hpp`](src/tailbrush.hpp)
