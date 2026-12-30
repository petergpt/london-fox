# 14 · Balance

[← 13](../13/README.md) · [All versions](../README.md) · [15 →](../15/README.md)

The fit uses 24 traced outlines to shape the coat while preserving trunk volume. Look at the junction of the cheek and neck as the head lifts.

| [![Balance, body](../../docs/gallery/14.webp)](../../docs/gallery/14.webp) | [![Balance, face](../../docs/gallery/14-face.webp)](../../docs/gallery/14-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `junction.hpp`](src/junction.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,179,547 | 244 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 14
python3 fox.py view 14
```

The first writes four native PNGs in `build/14/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/14/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`capacity.cpp`](src/capacity.cpp) · [`envelope.cpp`](src/envelope.cpp) · [`inside.hpp`](src/inside.hpp) · [`junction.hpp`](src/junction.hpp) · [`plume.hpp`](src/plume.hpp)
- **Modified** [`body.hpp`](src/body.hpp) · [`oral.hpp`](src/oral.hpp) · [`pelage.hpp`](src/pelage.hpp)
