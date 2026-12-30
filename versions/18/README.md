# 18 · Silver

[← 17](../17/README.md) · [All versions](../README.md) · [19 →](../19/README.md)

Small variations in the coat stay attached to the skin. This lets the fox turn under changing light without moving the markings across her flank.

| [![Silver, body](../../docs/gallery/18.webp)](../../docs/gallery/18.webp) | [![Silver, face](../../docs/gallery/18-face.webp)](../../docs/gallery/18-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `imprint.hpp`](src/imprint.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,184,140 | 244 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 18
python3 fox.py view 18
```

The first writes four native PNGs in `build/18/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/18/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`imprint.hpp`](src/imprint.hpp) · [`pigment/splat.cpp`](src/pigment/splat.cpp) · [`tailbrush.hpp`](src/tailbrush.hpp)
- **Modified** [`brush17.hpp`](src/brush17.hpp) · [`fox.cpp`](src/fox.cpp) · [`junction.hpp`](src/junction.hpp) · [`mouthfit.hpp`](src/mouthfit.hpp) · [`oral.hpp`](src/oral.hpp)
