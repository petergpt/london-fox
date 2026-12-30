# 30 · Sorrel

[← 29](../29/README.md) · [All versions](../README.md) · [31 →](../31/README.md)

Tiny roots attach to the four moving eyelid surfaces. Step through the blink near frame 764 to see the hairs travel with each lid.

| [![Sorrel, body](../../docs/gallery/30.webp)](../../docs/gallery/30.webp) | [![Sorrel, face](../../docs/gallery/30-face.webp)](../../docs/gallery/30-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `lash30.hpp`](src/lash30.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 300,217 | 585,524 | 1,184,301 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 30
python3 fox.py view 30
```

The first writes four native PNGs in `build/30/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/30/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`hem30.hpp`](src/hem30.hpp) · [`lash30.hpp`](src/lash30.hpp)
- **Modified** [`crease30.hpp`](src/crease30.hpp) · [`dental.hpp`](src/dental.hpp) · [`fox.cpp`](src/fox.cpp)
