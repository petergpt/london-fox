# 26 · Hazel

[← 25](../25/README.md) · [All versions](../README.md) · [27 →](../27/README.md)

The corners of the eyelids roll towards the nose. A separate colour adjustment adds detail in the brow and along the bridge.

| [![Hazel, body](../../docs/gallery/26.webp)](../../docs/gallery/26.webp) | [![Hazel, face](../../docs/gallery/26-face.webp)](../../docs/gallery/26-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `imprint.hpp`](src/imprint.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,177,917 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 26
python3 fox.py view 26
```

The first writes four native PNGs in `build/26/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/26/index.html` for WebGPU.

## C++ changes since the previous version

- **Modified** [`fox.cpp`](src/fox.cpp) · [`imprint.hpp`](src/imprint.hpp) · [`ocular.hpp`](src/ocular.hpp)
