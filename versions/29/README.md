# 29 · Bracken

[← 28](../28/README.md) · [All versions](../README.md) · [30 →](../30/README.md)

A pale fragment in the recording moved after a lick and disappeared. This version removes that fragment from the nose, leaving the moving highlights on the wet surface.

| [![Bracken, body](../../docs/gallery/29.webp)](../../docs/gallery/29.webp) | [![Bracken, face](../../docs/gallery/29-face.webp)](../../docs/gallery/29-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `rhinarium.hpp`](src/rhinarium.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 300,217 | 585,524 | 1,176,659 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 29
python3 fox.py view 29
```

The first writes four native PNGs in `build/29/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/29/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`auricle29.hpp`](src/auricle29.hpp) · [`bib28.hpp`](src/bib28.hpp) · [`crease30.hpp`](src/crease30.hpp) · [`loft.hpp`](src/loft.hpp)
- **Modified** [`barbs24.hpp`](src/barbs24.hpp) · [`coat.hpp`](src/coat.hpp) · [`comb20.hpp`](src/comb20.hpp) · [`dental.hpp`](src/dental.hpp) · [`fox.cpp`](src/fox.cpp) · [`geometry.hpp`](src/geometry.hpp) · [`haunch27.hpp`](src/haunch27.hpp) · [`oral.hpp`](src/oral.hpp) · [`rhinarium.hpp`](src/rhinarium.hpp) · [`roan21.hpp`](src/roan21.hpp) · [`rostrum.hpp`](src/rostrum.hpp) · [`skull.hpp`](src/skull.hpp)
- **Removed** `fleck.hpp`
