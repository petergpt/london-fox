# 01 · First sculpt

[All versions](../README.md) · [02 →](../02/README.md)

Start with the bare head. The skull takes shape from a series of cross sections, with the line between the pupils as a reference.

![First sculpt, head study](../../docs/gallery/01.webp)

[Open `fox.cpp`](src/fox.cpp) · [Read `skull.hpp`](src/skull.hpp) · [All source files](src/)

| Vertices | Triangles | Generated strands | Joints | Poses |
| ---: | ---: | ---: | ---: | ---: |
| 76,842 | 146,240 | 0 | 59 | 4 |

## Try this version

Run either command from the repository root after [setup](../../docs/build.md).

```sh
python3 fox.py render 1
python3 fox.py view 1
```

The first writes four native PNGs in `build/01/work/`. The second packages the [motion](../../tracks/README.md) and model into `build/01/index.html` for WebGPU.
