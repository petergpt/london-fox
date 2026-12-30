# Verify the build

[London Fox](../README.md) · [Setup](build.md) · [Motion format](../tracks/README.md)

## Check a fresh checkout

Run this in the repository root before editing anything. It uses only the Python standard library.

```sh
python3 tools/check.py
```

The [input manifest](../tools/inputs.sha256) records the 1,713 C++ files in the 39 snapshots, the calibration and motion data, the viewer’s lighting and colour tables, and the model catalog. The check also compares the vertex, face, strand, joint and frame counts of each version with its motion header.

To decode and check every motion track, install NumPy as described in [Setup](build.md), then run the following command.

```sh
python3 tools/tracks.py verify
```

## Rebuild Hawthorn

```sh
python3 fox.py view 39
python3 tools/check.py --model 39
```

Open `build/39/index.html` to inspect the ears, eyes and whiskers in motion. The second command repacks the generated `model.raw` and compares its SHA-256 digest with the [reference for version 39](../tools/studio.json). The check covers the packed geometry, fur, joint bindings and motion before compression. It excludes the HTML, shaders and rendered pixels.

| Hawthorn | Reference |
| --- | ---: |
| Curved strands | 1,274,242 |
| Joints | 253 |
| Frames | 1,240 |

The same commands work with any version from 1 to 39. Rebuild after each edit. A different compiler, processor or maths library can change floating-point results, and an intentional change to the model can also change the digest. For those builds, inspect the counts in [the catalog](../catalog.json), compare the [gallery](../versions/README.md) and play the motion.

## What the checks establish

The C++ files match the archived source snapshots byte for byte. The colour inputs include three processed face samples in [observations.png](../study/observations.png). The original movie is unnecessary for building or testing.

Matching the reference means the same 3D data reached the viewer. Lighting, browser settings and display resolution still affect the image. A single camera could only record some viewing angles, so the [model guide](model.md) describes which details were inferred.

## Tested builds

On Apple silicon with Apple Clang, versions 01–12 and 39 reproduced the reference packet byte for byte. The other versions have source and input checks. GCC 15 on macOS produced two fewer surface vertices for Hawthorn. The skin binding check stopped the build, so use Clang to reproduce that version.
