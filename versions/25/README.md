# 25 · Rise

[← 24](../24/README.md) · [All versions](../README.md) · [26 →](../26/README.md)

At the start of the movement the shoulders and elbows come closer together. Watch the ears bend over their rolled rims as the head lowers.

| [![Rise, body](../../docs/gallery/25.webp)](../../docs/gallery/25.webp) | [![Rise, face](../../docs/gallery/25-face.webp)](../../docs/gallery/25-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `pinnae.hpp`](src/pinnae.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,177,734 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 25
python3 fox.py view 25
```

The first writes four native PNGs in `build/25/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/25/index.html` for WebGPU.

## C++ changes since the previous version

- **Modified** [`pinnae.hpp`](src/pinnae.hpp)
