# 03 · Markings

[← 02](../02/README.md) · [All versions](../README.md) · [04 →](../04/README.md)

The face takes its colour from three aligned views. The direction of each surface patch determines how much each view contributes.

![Markings, head study](../../docs/gallery/03.webp)

[Open `fox.cpp`](src/fox.cpp) · [Read `pigment.hpp`](src/pigment.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Poses |
| ---: | ---: | ---: | ---: | ---: |
| 76,842 | 146,240 | 500,957 | 61 | 4 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 3
python3 fox.py view 3
```

The first writes four native PNGs in `build/03/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/03/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`pigment.hpp`](src/pigment.hpp)
- **Modified** [`coat.hpp`](src/coat.hpp) · [`fox.cpp`](src/fox.cpp) · [`render.hpp`](src/render.hpp) · [`skull.hpp`](src/skull.hpp)
