# 15 · Woodland

[← 14](../14/README.md) · [All versions](../README.md) · [16 →](../16/README.md)

The fitted colour map stays with the animal as she turns. This release also tested the model against the woodland in the recorded view. The standalone viewer uses a neutral backdrop.

| [![Woodland, body](../../docs/gallery/15.webp)](../../docs/gallery/15.webp) | [![Woodland, face](../../docs/gallery/15-face.webp)](../../docs/gallery/15-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `dye.hpp`](src/dye.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,176,859 | 244 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 15
python3 fox.py view 15
```

The first writes four native PNGs in `build/15/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/15/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`dye.hpp`](src/dye.hpp) · [`mouthfit.hpp`](src/mouthfit.hpp) · [`pile.hpp`](src/pile.hpp) · [`profilefit.hpp`](src/profilefit.hpp)
- **Modified** [`body_colour.hpp`](src/body_colour.hpp) · [`coat.hpp`](src/coat.hpp) · [`fox.cpp`](src/fox.cpp) · [`ocular.hpp`](src/ocular.hpp) · [`oral.hpp`](src/oral.hpp) · [`paws.hpp`](src/paws.hpp) · [`pelage.hpp`](src/pelage.hpp) · [`pinnae.hpp`](src/pinnae.hpp) · [`plume.hpp`](src/plume.hpp) · [`skull.hpp`](src/skull.hpp)
