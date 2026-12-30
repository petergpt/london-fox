# 12 · Daylight

[← 11](../11/README.md) · [All versions](../README.md) · [13 →](../13/README.md)

The nose has a continuous surface around both nostrils and the centre cleft. This release also introduced WebGPU lighting and local joint rotations for motion playback.

| [![Daylight, body](../../docs/gallery/12.webp)](../../docs/gallery/12.webp) | [![Daylight, face](../../docs/gallery/12-face.webp)](../../docs/gallery/12-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `rhinarium.hpp`](src/rhinarium.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 248,230 | 483,380 | 1,164,953 | 244 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 12
python3 fox.py view 12
```

The first writes four native PNGs in `build/12/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/12/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`fleck.hpp`](src/fleck.hpp) · [`markings.hpp`](src/markings.hpp) · [`rhinarium.hpp`](src/rhinarium.hpp)
- **Modified** [`body.hpp`](src/body.hpp) · [`fox.cpp`](src/fox.cpp) · [`geometry.hpp`](src/geometry.hpp) · [`oral.hpp`](src/oral.hpp) · [`render.hpp`](src/render.hpp) · [`skull.hpp`](src/skull.hpp)
