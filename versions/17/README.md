# 17 · Continuity

[← 16](../16/README.md) · [All versions](../README.md) · [18 →](../18/README.md)

Long hairs climb towards the ridge of the back while others fall over the thigh. The coat follows the moving skin through the turn.

| [![Continuity, body](../../docs/gallery/17.webp)](../../docs/gallery/17.webp) | [![Continuity, face](../../docs/gallery/17-face.webp)](../../docs/gallery/17-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `brush17.hpp`](src/brush17.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,187,442 | 244 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 17
python3 fox.py view 17
```

The first writes four native PNGs in `build/17/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/17/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`brush17.hpp`](src/brush17.hpp) · [`socks.hpp`](src/socks.hpp)
- **Modified** [`body.hpp`](src/body.hpp) · [`fox.cpp`](src/fox.cpp) · [`junction.hpp`](src/junction.hpp) · [`mouthfit.hpp`](src/mouthfit.hpp) · [`ocular.hpp`](src/ocular.hpp) · [`pelage.hpp`](src/pelage.hpp) · [`pinnae.hpp`](src/pinnae.hpp) · [`plume.hpp`](src/plume.hpp)
