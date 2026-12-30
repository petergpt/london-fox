# 36 · Maple

[← 35](../35/README.md) · [All versions](../README.md) · [37 →](../37/README.md)

The forelegs take the fox’s weight as she rises. Longer hairs below the base of the tail bend towards its underside, softening the edge where it joins the body.

| [![Maple, body](../../docs/gallery/36.webp)](../../docs/gallery/36.webp) | [![Maple, face](../../docs/gallery/36-face.webp)](../../docs/gallery/36-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `socket36.hpp`](src/socket36.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 300,217 | 585,524 | 1,265,918 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 36
python3 fox.py view 36
```

The first writes four native PNGs in `build/36/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/36/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`socket36.hpp`](src/socket36.hpp)
- **Modified** [`fox.cpp`](src/fox.cpp)
