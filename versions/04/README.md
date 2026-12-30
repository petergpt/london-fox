# 04 · Expression

[← 03](../03/README.md) · [All versions](../README.md) · [05 →](../05/README.md)

The eyes catch the light and the cheeks enclose the back of the mouth. Open the yawn pose and look behind the jaw from the side.

![Expression, head study](../../docs/gallery/04.webp)

[Open `fox.cpp`](src/fox.cpp) · [Read `mouth.hpp`](src/mouth.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Poses |
| ---: | ---: | ---: | ---: | ---: |
| 80,678 | 153,544 | 407,350 | 61 | 4 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 4
python3 fox.py view 4
```

The first writes four native PNGs in `build/04/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/04/index.html` for WebGPU.

## C++ changes since the previous version

- **Modified** [`fox.cpp`](src/fox.cpp) · [`mouth.hpp`](src/mouth.hpp) · [`pigment.hpp`](src/pigment.hpp) · [`render.hpp`](src/render.hpp) · [`skull.hpp`](src/skull.hpp)
