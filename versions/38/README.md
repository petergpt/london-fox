# 38 · Linden

[← 37](../37/README.md) · [All versions](../README.md) · [39 →](../39/README.md)

The outer corners of the eyes gain short guard hairs above a dark fringe. Watch the throat and shoulders as the fox settles into the bow.

| [![Linden, body](../../docs/gallery/38.webp)](../../docs/gallery/38.webp) | [![Linden, face](../../docs/gallery/38-face.webp)](../../docs/gallery/38-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `silk38.hpp`](src/silk38.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 300,217 | 585,524 | 1,272,400 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 38
python3 fox.py view 38
```

The first writes four native PNGs in `build/38/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/38/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`bib38.hpp`](src/bib38.hpp) · [`fan38.hpp`](src/fan38.hpp) · [`plume38.hpp`](src/plume38.hpp) · [`silk38.hpp`](src/silk38.hpp)
- **Modified** [`auricle29.hpp`](src/auricle29.hpp) · [`fox.cpp`](src/fox.cpp)
