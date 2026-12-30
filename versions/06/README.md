# 06 · First body

[← 05](../05/README.md) · [All versions](../README.md) · [07 →](../07/README.md)

The head now sits on a body with four legs and a tail. The three standing poses make it possible to compare the neck and shoulders as the head turns.

| [![First body, body](../../docs/gallery/06.webp)](../../docs/gallery/06.webp) | [![First body, face](../../docs/gallery/06-face.webp)](../../docs/gallery/06-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `body.hpp`](src/body.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Poses |
| ---: | ---: | ---: | ---: | ---: |
| 130,162 | 247,552 | 968,178 | 61 | 3 |

The interactive viewer samples 475,000 of these strands to keep playback responsive.

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 6
python3 fox.py view 6
```

The first writes four native PNGs in `build/06/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/06/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`archive.hpp`](src/archive.hpp) · [`body.hpp`](src/body.hpp) · [`portrait.cpp`](src/portrait.cpp)
- **Modified** [`fox.cpp`](src/fox.cpp) · [`skull.hpp`](src/skull.hpp)
