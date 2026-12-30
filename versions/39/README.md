# 39 · Hawthorn

[← 38](../38/README.md) · [All versions](../README.md)

A final pass adds 1,842 fine hairs to the exposed edges of the ears. The other 1,272,400 roots keep their previous order. The eyes show more iris through the reflections.

| [![Hawthorn, body](../../docs/gallery/39.webp)](../../docs/gallery/39.webp) | [![Hawthorn, face](../../docs/gallery/39-face.webp)](../../docs/gallery/39-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `rim39.hpp`](src/rim39.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 300,217 | 585,524 | 1,274,242 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 39
python3 fox.py view 39
```

The first writes four native PNGs in `build/39/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/39/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`rim39.hpp`](src/rim39.hpp)
- **Modified** [`fox.cpp`](src/fox.cpp)
