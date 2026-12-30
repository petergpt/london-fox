# 34 · Juniper

[← 33](../33/README.md) · [All versions](../README.md) · [35 →](../35/README.md)

The underside of the muzzle curves around the canine sockets. Compare the closed-mouth profile with the fully open jaw in the second yawn.

| [![Juniper, body](../../docs/gallery/34.webp)](../../docs/gallery/34.webp) | [![Juniper, face](../../docs/gallery/34-face.webp)](../../docs/gallery/34-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `pad34.hpp`](src/pad34.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 300,217 | 585,524 | 1,265,918 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 34
python3 fox.py view 34
```

The first writes four native PNGs in `build/34/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/34/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`pad34.hpp`](src/pad34.hpp) · [`temple34.hpp`](src/temple34.hpp)
- **Modified** [`auricle29.hpp`](src/auricle29.hpp) · [`dental.hpp`](src/dental.hpp) · [`fox.cpp`](src/fox.cpp) · [`lip27.hpp`](src/lip27.hpp)
