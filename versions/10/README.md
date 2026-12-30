# 10 · Winter coat

[← 09](../09/README.md) · [All versions](../README.md) · [11 →](../11/README.md)

Short underfur sits beneath longer guard hairs. Their colours, lengths and growth directions vary along the trunk, flank and tail.

| [![Winter coat, body](../../docs/gallery/10.webp)](../../docs/gallery/10.webp) | [![Winter coat, face](../../docs/gallery/10-face.webp)](../../docs/gallery/10-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `pelage.hpp`](src/pelage.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 208,697 | 406,236 | 1,001,539 | 243 | 1,240 |

The interactive viewer samples 590,000 of these strands to keep playback responsive.

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 10
python3 fox.py view 10
```

The first writes four native PNGs in `build/10/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/10/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`pelage.hpp`](src/pelage.hpp)
- **Modified** [`body.hpp`](src/body.hpp) · [`coat.hpp`](src/coat.hpp)
