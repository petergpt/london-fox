# 23 · Fern

[← 22](../22/README.md) · [All versions](../README.md) · [24 →](../24/README.md)

The toes draw closer over the pads. The opening rise and the change of support near frame 488 show how paw shape and contact work together.

| [![Fern, body](../../docs/gallery/23.webp)](../../docs/gallery/23.webp) | [![Fern, face](../../docs/gallery/23-face.webp)](../../docs/gallery/23-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `digits23.hpp`](src/digits23.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,176,204 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 23
python3 fox.py view 23
```

The first writes four native PNGs in `build/23/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/23/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`digits23.hpp`](src/digits23.hpp) · [`temple22.hpp`](src/temple22.hpp)
- **Modified** [`coat.hpp`](src/coat.hpp) · [`fox.cpp`](src/fox.cpp) · [`mouthfit.hpp`](src/mouthfit.hpp) · [`plume.hpp`](src/plume.hpp) · [`tailbrush.hpp`](src/tailbrush.hpp)
