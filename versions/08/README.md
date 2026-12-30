# 08 · Footwork

[← 07](../07/README.md) · [All versions](../README.md) · [09 →](../09/README.md)

The C++ in this version is unchanged from 07. The motion track changes where the feet land, how the spine follows the step and how the tail swings behind it.

| [![Footwork, body](../../docs/gallery/08.webp)](../../docs/gallery/08.webp) | [![Footwork, face](../../docs/gallery/08-face.webp)](../../docs/gallery/08-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `body.hpp`](src/body.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 130,162 | 247,552 | 968,178 | 61 | 1,240 |

The interactive viewer samples 430,000 of these strands to keep playback responsive.

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 8
python3 fox.py view 8
```

The first writes four native PNGs in `build/08/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/08/index.html` for WebGPU.

## C++ changes since the previous version

The C++ files match the preceding version. The movement data changed.
