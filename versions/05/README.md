# 05 · Likeness

[← 04](../04/README.md) · [All versions](../README.md) · [06 →](../06/README.md)

This last head study adjusts the muzzle and eye line. Compare the profile and the larger opening of the jaw with version 04.

![Likeness, head study](../../docs/gallery/05.webp)

[Open `fox.cpp`](src/fox.cpp) · [Read `skull.hpp`](src/skull.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Poses |
| ---: | ---: | ---: | ---: | ---: |
| 80,678 | 153,544 | 489,703 | 61 | 4 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 5
python3 fox.py view 5
```

The first writes four native PNGs in `build/05/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/05/index.html` for WebGPU.

## C++ changes since the previous version

- **Modified** [`coat.hpp`](src/coat.hpp) · [`fox.cpp`](src/fox.cpp) · [`mouth.hpp`](src/mouth.hpp) · [`pigment.hpp`](src/pigment.hpp) · [`render.hpp`](src/render.hpp) · [`skull.hpp`](src/skull.hpp)
