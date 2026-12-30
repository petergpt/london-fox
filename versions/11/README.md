# 11 · Facial motion

[← 10](../10/README.md) · [All versions](../README.md) · [12 →](../12/README.md)

The ears now fold and turn as the face moves. Inspect the closed eyelids and the drop of the tongue at the height of the second yawn.

| [![Facial motion, body](../../docs/gallery/11.webp)](../../docs/gallery/11.webp) | [![Facial motion, face](../../docs/gallery/11-face.webp)](../../docs/gallery/11-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `pinnae.hpp`](src/pinnae.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 233,498 | 454,492 | 1,094,817 | 243 | 1,240 |

The interactive viewer samples 635,000 of these strands to keep playback responsive.

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 11
python3 fox.py view 11
```

The first writes four native PNGs in `build/11/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/11/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`eyelight.hpp`](src/eyelight.hpp) · [`ocular.hpp`](src/ocular.hpp) · [`oral.hpp`](src/oral.hpp) · [`pinnae.hpp`](src/pinnae.hpp)
- **Modified** [`body.hpp`](src/body.hpp) · [`fox.cpp`](src/fox.cpp) · [`pelage.hpp`](src/pelage.hpp) · [`render.hpp`](src/render.hpp) · [`skull.hpp`](src/skull.hpp)
