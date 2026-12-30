# 20 · Instinct

[← 19](../19/README.md) · [All versions](../README.md) · [21 →](../21/README.md)

More controls let the tongue drop and swing as the muzzle tilts. Compare the first yawn with the one near the end of the movement.

| [![Instinct, body](../../docs/gallery/20.webp)](../../docs/gallery/20.webp) | [![Instinct, face](../../docs/gallery/20-face.webp)](../../docs/gallery/20-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `oral.hpp`](src/oral.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,176,072 | 252 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 20
python3 fox.py view 20
```

The first writes four native PNGs in `build/20/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/20/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`comb20.hpp`](src/comb20.hpp) · [`sable.hpp`](src/sable.hpp)
- **Modified** [`body.hpp`](src/body.hpp) · [`dental.hpp`](src/dental.hpp) · [`fox.cpp`](src/fox.cpp) · [`geometry.hpp`](src/geometry.hpp) · [`mouthfit.hpp`](src/mouthfit.hpp) · [`ocular.hpp`](src/ocular.hpp) · [`oral.hpp`](src/oral.hpp) · [`pinnae.hpp`](src/pinnae.hpp)
