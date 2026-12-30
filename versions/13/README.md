# 13 · In step

[← 12](../12/README.md) · [All versions](../README.md) · [14 →](../14/README.md)

A closer match to the filmed view exposed differences around the feet and eyes. Inspect the separate toes and their supporting pads during the bow.

| [![In step, body](../../docs/gallery/13.webp)](../../docs/gallery/13.webp) | [![In step, face](../../docs/gallery/13-face.webp)](../../docs/gallery/13-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `paws.hpp`](src/paws.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,168,779 | 244 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 13
python3 fox.py view 13
```

The first writes four native PNGs in `build/13/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/13/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`body_colour.hpp`](src/body_colour.hpp) · [`dental.hpp`](src/dental.hpp) · [`paws.hpp`](src/paws.hpp) · [`vibrissae.hpp`](src/vibrissae.hpp)
- **Modified** [`body.hpp`](src/body.hpp) · [`coat.hpp`](src/coat.hpp) · [`ocular.hpp`](src/ocular.hpp) · [`oral.hpp`](src/oral.hpp) · [`pelage.hpp`](src/pelage.hpp) · [`pinnae.hpp`](src/pinnae.hpp) · [`rhinarium.hpp`](src/rhinarium.hpp) · [`skull.hpp`](src/skull.hpp)
