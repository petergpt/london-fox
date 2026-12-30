# 37 · Aspen

[← 36](../36/README.md) · [All versions](../README.md) · [38 →](../38/README.md)

Part of the cheek now follows the opening jaw. The two sides move by different amounts. Groups of copper and pale hairs part across the brow.

| [![Aspen, body](../../docs/gallery/37.webp)](../../docs/gallery/37.webp) | [![Aspen, face](../../docs/gallery/37-face.webp)](../../docs/gallery/37-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `fold37.hpp`](src/fold37.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 300,217 | 585,524 | 1,265,918 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 37
python3 fox.py view 37
```

The first writes four native PNGs in `build/37/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/37/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`brindle37.hpp`](src/brindle37.hpp) · [`crown37.hpp`](src/crown37.hpp) · [`fold37.hpp`](src/fold37.hpp)
- **Modified** [`coat.hpp`](src/coat.hpp) · [`fox.cpp`](src/fox.cpp) · [`shank.hpp`](src/shank.hpp)
