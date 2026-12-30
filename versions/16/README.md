# 16 · Stride

[← 15](../15/README.md) · [All versions](../README.md) · [17 →](../17/README.md)

The tissue fit uses both silhouette matches and the visible travel of the fur. The linked solver shows how those measurements interact over time.

| [![Stride, body](../../docs/gallery/16.webp)](../../docs/gallery/16.webp) | [![Stride, face](../../docs/gallery/16-face.webp)](../../docs/gallery/16-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `motion/slide.cpp`](src/motion/slide.cpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,176,199 | 244 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 16
python3 fox.py view 16
```

The first writes four native PNGs in `build/16/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/16/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`dapple.hpp`](src/dapple.hpp) · [`motion/slide.cpp`](src/motion/slide.cpp) · [`polar3.cpp`](src/polar3.cpp)
- **Modified** [`dental.hpp`](src/dental.hpp) · [`fox.cpp`](src/fox.cpp) · [`junction.hpp`](src/junction.hpp) · [`mouthfit.hpp`](src/mouthfit.hpp) · [`oral.hpp`](src/oral.hpp) · [`render.hpp`](src/render.hpp)
