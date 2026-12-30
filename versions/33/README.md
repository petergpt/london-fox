# 33 · Fallow

[← 32](../32/README.md) · [All versions](../README.md) · [34 →](../34/README.md)

The markings follow the direction of the swept hairs beside the eyes. The ear folds, forelegs and shape of the tail tip also change in this version.

| [![Fallow, body](../../docs/gallery/33.webp)](../../docs/gallery/33.webp) | [![Fallow, face](../../docs/gallery/33-face.webp)](../../docs/gallery/33-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `stripe33.hpp`](src/stripe33.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 300,217 | 585,524 | 1,249,197 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 33
python3 fox.py view 33
```

The first writes four native PNGs in `build/33/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/33/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`flag33.hpp`](src/flag33.hpp) · [`stripe33.hpp`](src/stripe33.hpp)
- **Modified** [`auricle29.hpp`](src/auricle29.hpp) · [`fox.cpp`](src/fox.cpp)
