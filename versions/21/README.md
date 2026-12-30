# 21 · Bramble

[← 20](../20/README.md) · [All versions](../README.md) · [22 →](../22/README.md)

The lower lip moves independently of the jaw. The tongue bends back, slides over the incisors and wipes the nose. The rig reaches 253 joints here.

| [![Bramble, body](../../docs/gallery/21.webp)](../../docs/gallery/21.webp) | [![Bramble, face](../../docs/gallery/21-face.webp)](../../docs/gallery/21-face.webp) |
| --- | --- |
| Full body | Face |

[Open `fox.cpp`](src/fox.cpp) · [Read `oral.hpp`](src/oral.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Frames |
| ---: | ---: | ---: | ---: | ---: |
| 301,248 | 587,316 | 1,176,209 | 253 | 1,240 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 21
python3 fox.py view 21
```

The first writes four native PNGs in `build/21/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/21/index.html` for WebGPU.

## C++ changes since the previous version

- **New** [`digits21.hpp`](src/digits21.hpp) · [`muzzle21.hpp`](src/muzzle21.hpp) · [`roan21.hpp`](src/roan21.hpp)
- **Modified** [`fox.cpp`](src/fox.cpp) · [`geometry.hpp`](src/geometry.hpp) · [`mouthfit.hpp`](src/mouthfit.hpp) · [`ocular.hpp`](src/ocular.hpp) · [`oral.hpp`](src/oral.hpp)
