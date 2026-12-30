# 24 · Quill

[← 23](../23/README.md) · [All versions](../README.md) · [25 →](../25/README.md)

Small groups break up the even texture of the coat. The pass deliberately leaves the skull, feet and tail alone.

| [![Quill, body](../../docs/gallery/24.webp)](../../docs/gallery/24.webp) | [![Quill, face](../../docs/gallery/24-face.webp)](../../docs/gallery/24-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `barbs24.hpp`](src/barbs24.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,176,204 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 24
python3 fox.py view 24
```

The first writes four native PNGs in `build/24/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/24/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`barbs24.hpp`](src/barbs24.hpp)
- **Modified** [`fox.cpp`](src/fox.cpp)
