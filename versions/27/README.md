# 27 · Alder

[← 26](../26/README.md) · [All versions](../README.md) · [28 →](../28/README.md)

Different comb directions on the left and right carry the coat from the flank over the thigh. The movement also refines the rear step and two quick licks.

| [![Alder, body](../../docs/gallery/27.webp)](../../docs/gallery/27.webp) | [![Alder, face](../../docs/gallery/27-face.webp)](../../docs/gallery/27-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `haunch27.hpp`](src/haunch27.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,177,917 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 27
python3 fox.py view 27
```

The first writes four native PNGs in `build/27/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/27/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`digits27.hpp`](src/digits27.hpp) · [`haunch27.hpp`](src/haunch27.hpp) · [`lip27.hpp`](src/lip27.hpp)
- **Modified** [`fox.cpp`](src/fox.cpp) · [`shank.hpp`](src/shank.hpp)
