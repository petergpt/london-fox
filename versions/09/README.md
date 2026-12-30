# 09 · Continuous skin

[← 08](../08/README.md) · [All versions](../README.md) · [10 →](../10/README.md)

The trunk and upper legs meet in a continuous surface. Watch the shoulder as the fox shifts from sitting to supporting her weight on the forelegs.

| [![Continuous skin, body](../../docs/gallery/09.webp)](../../docs/gallery/09.webp) | [![Continuous skin, face](../../docs/gallery/09-face.webp)](../../docs/gallery/09-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `union.hpp`](src/union.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 208,697 | 406,236 | 835,484 | 243 | 1,240 |

The interactive viewer samples 460,000 of these strands to keep playback responsive.

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 9
python3 fox.py view 9
```

The first writes four native PNGs in `build/09/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/09/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`relax.cpp`](src/relax.cpp) · [`union.hpp`](src/union.hpp)
- **Modified** [`archive.hpp`](src/archive.hpp) · [`body.hpp`](src/body.hpp) · [`fox.cpp`](src/fox.cpp) · [`geometry.hpp`](src/geometry.hpp)
