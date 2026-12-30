# London Fox

A London red fox reconstructed in C++ from 49.6 seconds of footage. Follow her from a bare head sculpt to **Hawthorn**, a 3D model with 253 joints and 1,274,242 curved strands of fur.

[Browse all 39 versions](versions/README.md) · [Read the final C++ generator](versions/39/src/fox.cpp) · [Explore the model](docs/model.md)

![Hawthorn standing with her head turned towards the camera, rendered from the 3D model](docs/images/viewer.webp)

## Run it locally

Use Python 3.9 or newer, Clang with C++17, `pkg-config` and the development files for libpng. See [setup and troubleshooting](docs/build.md) for platform notes.

From the repository root, render four PNGs with the C++ software renderer.

```sh
python3 fox.py render 39
```

Open `build/39/work/stand-turn.png`. For the interactive viewer, add NumPy and build the local HTML file.

```sh
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install numpy
python3 fox.py view 39
```

Open `build/39/index.html` in a WebGPU browser with hardware acceleration enabled. Select **Listen** to see the pose above, then **Eyes** for a close-up. Drag to orbit, scroll to zoom and press **Space** to play or pause. The viewer runs offline and uses more detailed lighting than the C++ stills.

## Follow the changes

| [01 · First sculpt](versions/01/README.md) | [02 · First coat](versions/02/README.md) | [06 · First body](versions/06/README.md) | [39 · Hawthorn](versions/39/README.md) |
| --- | --- | --- | --- |
| [![Bare head and eyes](docs/gallery/01.webp)](versions/01/src/fox.cpp) | [![First fur and whiskers](docs/gallery/02.webp)](versions/02/src/fox.cpp) | [![First complete standing fox](docs/gallery/06.webp)](versions/06/src/fox.cpp) | [![Final facial markings and ear rims](docs/gallery/39-face.webp)](versions/39/src/fox.cpp) |

Use `python3 fox.py list` to see the versions. Replace `39` in either command with any number from `1` to `39`. Versions 01–05 have four head poses, version 06 has three standing poses and versions 07–39 each have the full 1,240-frame movement.

For a small change you can trace through the code, compare [Linden](versions/38/src/fox.cpp) and [Hawthorn](versions/39/src/fox.cpp). The final pass [adds 1,842 hairs along the ear rims](versions/39/src/rim39.hpp) while keeping the existing roots in place.

![A closer look at Hawthorn’s face, eyes and ear rims in the 3D render](docs/images/eyes.webp)

## What’s included

- [The 39 C++ versions](versions/README.md), [calibrated inputs](study/) and [motion tracks](tracks/README.md) let you rebuild the fox. The [colour palette](study/observations.png) contains three processed crops of the face. The original video stays outside the repository.
- [The viewer](preview/) plays the motion on the geometry you generate. [The model guide](docs/model.md) explains the fur, skin and facial controls.
- [Build checks](docs/verification.md) describe what was tested. The recording came from one camera, so the far side, underside, fine markings and physical scale are estimates.

The [MIT License](LICENSE) covers all code, calibration files, model data, motion tracks, documentation and images in this repository.
