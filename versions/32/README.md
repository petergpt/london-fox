# 32 · Clover

[← 31](../31/README.md) · [All versions](../README.md) · [33 →](../33/README.md)

Short hairs fan up the bridge from the inner lid corners. The roots follow the folds and leave the wet margin of each eye clear.

| [![Clover, body](../../docs/gallery/32.webp)](../../docs/gallery/32.webp) | [![Clover, face](../../docs/gallery/32-face.webp)](../../docs/gallery/32-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `eyedown32.hpp`](src/eyedown32.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 300,217 | 585,524 | 1,249,197 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 32
python3 fox.py view 32
```

The first writes four native PNGs in `build/32/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/32/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`eyedown32.hpp`](src/eyedown32.hpp)
- **Modified** [`fox.cpp`](src/fox.cpp)
