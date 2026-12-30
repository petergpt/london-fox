# 35 · Briar

[← 34](../34/README.md) · [All versions](../README.md) · [36 →](../36/README.md)

Unequal tufts of cream hair soften the lower edge of the russet coat. Follow the quick glance before the head turn and the last lick of the take.

| [![Briar, body](../../docs/gallery/35.webp)](../../docs/gallery/35.webp) | [![Briar, face](../../docs/gallery/35-face.webp)](../../docs/gallery/35-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `guard35.hpp`](src/guard35.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 300,217 | 585,524 | 1,265,918 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 35
python3 fox.py view 35
```

The first writes four native PNGs in `build/35/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/35/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`guard35.hpp`](src/guard35.hpp)
- **Modified** [`auricle29.hpp`](src/auricle29.hpp) · [`fox.cpp`](src/fox.cpp)
