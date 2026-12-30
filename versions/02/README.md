# 02 · First coat

[← 01](../01/README.md) · [All versions](../README.md) · [03 →](../03/README.md)

Individual roots now sit on the surface of the head. Follow the direction and bend of a strand from root to tip, then compare the outline around the cheeks with version 01.

![First coat, head study](../../docs/gallery/02.webp)

[Open `fox.cpp`](src/fox.cpp) · [Read `coat.hpp`](src/coat.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Poses |
| ---: | ---: | ---: | ---: | ---: |
| 76,842 | 146,240 | 256,304 | 61 | 4 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 2
python3 fox.py view 2
```

The first writes four native PNGs in `build/02/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/02/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`coat.hpp`](src/coat.hpp)
- **Modified** [`fox.cpp`](src/fox.cpp) · [`geometry.hpp`](src/geometry.hpp) · [`mouth.hpp`](src/mouth.hpp) · [`render.hpp`](src/render.hpp) · [`skull.hpp`](src/skull.hpp)
