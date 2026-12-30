# 22 · Canopy

[← 21](../21/README.md) · [All versions](../README.md) · [23 →](../23/README.md)

The light fit accounts for the pose of the body. Look at the pale chest in the bow and the grey shoulder tips during the long standing pose.

| [![Canopy, body](../../docs/gallery/22.webp)](../../docs/gallery/22.webp) | [![Canopy, face](../../docs/gallery/22-face.webp)](../../docs/gallery/22-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `pigment/field.cpp`](src/pigment/field.cpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,176,204 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 22
python3 fox.py view 22
```

The first writes four native PNGs in `build/22/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/22/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`pigment/field.cpp`](src/pigment/field.cpp)
- **Modified** [`pinnae.hpp`](src/pinnae.hpp)
