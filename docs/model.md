# Inside Hawthorn

[London Fox](../README.md) · [Build instructions](build.md) · [39 versions](../versions/README.md) · [Final source](../versions/39/src/fox.cpp)

A fox dips her head, pushes up from her hind legs and stretches forward. The shoulders slide under the fur. The nose comes close to the front paws. Later, a yawn exposes surfaces that were hidden in almost every other frame. Each action reveals a different part of the same animal.

| Portrait | Nose lick | Yawn |
| --- | --- | --- |
| [![An oblique portrait with the ears upright](images/portrait.webp)](images/portrait.webp) | [![The tongue curls across the nose](images/turn.webp)](images/turn.webp) | [![A wide yawn with the eyes shut](images/yawn.webp)](images/yawn.webp) |

These three views are renders of the final model.

## How the model is built

Start with [`runFox` in fox.cpp](../versions/39/src/fox.cpp#L71-L138). This function assembles Hawthorn in the order below. Numbers in names such as `rim39` identify the version that introduced that detail.

1. **Fit a common shape.** The original study tracked the camera, face, outline and paws across a single take. The movement and calibration files here contain the fitted result. You can rebuild the model without running that fit or obtaining the video.
2. **Build the surface.** [`body.hpp`](../versions/39/src/body.hpp) defines the resting proportions. [`union.hpp`](../versions/39/src/union.hpp) joins the trunk and limbs into a continuous skin. [`skull.hpp`](../versions/39/src/skull.hpp), [`ocular.hpp`](../versions/39/src/ocular.hpp) and [`oral.hpp`](../versions/39/src/oral.hpp) handle the head, eyes and mouth.
3. **Attach the coat.** [`coat.hpp`](../versions/39/src/coat.hpp) places roots on triangles. Each strand has a direction, bend, width, colour and up to four weighted joint influences. [`pelage.hpp`](../versions/39/src/pelage.hpp) varies length and direction across the body. The chin, eyelids, ear folds and tail have smaller, local adjustments.
4. **Move and light the animal.** The [motion track](../tracks/README.md) drives the pose. The [browser renderer](../preview/renderer.js) interpolates between samples. [`groom.wgsl`](../preview/groom.wgsl) draws the skin and tapered strands, estimates how much light penetrates the coat and places reflections on the curved eyes.

The final mesh has **300,217 vertices** and **585,524 triangles**. The coat adds **1,274,242 curved strands**. The 253 rig joints include controls that move small regions of skin.

## Where to look

Frame numbers start at zero. [Build version 39](build.md), open `build/39/index.html` and pause to inspect a pose. Orbit around the same pose to see what changes with the viewing angle.

| Frame | Time | Try this |
| ---: | ---: | --- |
| 0 | 0.00 s | Look down at the folded rear legs and the tail resting beside them. |
| 30 | 1.23 s | Follow the tip of the tongue as it sweeps over the nose. |
| 104 | 4.19 s | In profile, inspect the bend in the elbows during the bow. |
| 525 | 21.03 s | Orbit low as the fox sniffs near the ground. |
| 750 | 30.03 s | Move from the whole body to the eyes and compare the two ear rims. |
| 764 | 30.59 s | Step through the blink. Watch the short hairs move with each lid. |
| 1,173 | 46.95 s | Turn the camera during the yawn to see where the cheek folds. |

## Three changes worth reading

- **A mark that moved.** A pale speck on the nose shifted after a lick and disappeared. It appears in some early versions. [Bracken](../versions/29/README.md) removes that geometry. The wet nose still catches the light.
- **A cheek that moves with the jaw.** [`fold37.hpp`](../versions/37/src/fold37.hpp) transfers some of the cheek’s weight from the skull to the jaw. The two sides lift by different amounts during a yawn.
- **The last 1,842 hairs.** [`rim39.hpp`](../versions/39/src/rim39.hpp) samples the lip of each ear. [`rim39::grow()`](../versions/39/src/fox.cpp#L135) runs after the rest of the coat, preserving the strand order of [Linden](../versions/38/README.md). [Try changing their density](build.md#try-an-edit).

## Read the generated geometry

Run `python3 fox.py model 39`. [`archive.hpp`](../versions/39/src/archive.hpp) writes `build/39/model.raw` in the resting pose. On little-endian systems, each word is four bytes. The axis convention is positive Y up, positive Z towards the muzzle. Lengths use model centimetres.

| Section | Per record | Fields in order |
| --- | --- | --- |
| Header | 8 unsigned integers | Magic `0x464F5833`, format version, vertex count, triangle count, strand count, joint count, vertex stride and strand stride |
| Vertices | 19 floats | Position, normal, RGB, ambient occlusion, part ID, four joint IDs and four weights |
| Triangles | 3 unsigned integers | Zero-based indices into the vertex array |
| Strands | 25 floats | Root, displacement, bend, normal, RGB, width, ambient occlusion, four joint IDs and four weights |

The header strides count words. Joint IDs in vertex and strand records are stored as floating-point values. The companion `model.raw.charts.csv` lists each surface patch with its starting vertex, two subdivision counts and name. [The animation layout](../tracks/README.md) explains how to read motion separately from the mesh.

To inspect the 150 MiB model in Python, map each section with NumPy. This reads only the pages you touch.

```python
import numpy as np

path = "build/39/model.raw"
magic, fmt, nv, nt, nh, joints, vs, hs = map(int, np.fromfile(path, "<u4", 8))
assert (magic, fmt, vs, hs) == (0x464F5833, 1, 19, 25)
tri_start = 32 + nv * vs * 4
fur_start = tri_start + nt * 12
vertices = np.memmap(path, "<f4", "r", offset=32, shape=(nv, vs))
triangles = np.memmap(path, "<u4", "r", offset=tri_start, shape=(nt, 3))
strands = np.memmap(path, "<f4", "r", offset=fur_start, shape=(nh, hs))

print(vertices[triangles[0], :3])  # First triangle in centimetres
print(strands[0, :3])             # Root of the first strand
```

For example, `np.ptp(vertices[:, :3], axis=0).round(1)` gives the width, height and depth of the resting mesh. Hawthorn spans roughly 18.1 × 47.0 × 106.8 cm before adding the coat.

## What one camera leaves open

The footage constrains the visible outline, timing and colour. Depth, the underside, far-side markings, mouth anatomy, fine iris fibres and absolute scale require interpretation. The [verification notes](verification.md) describe reproducibility checks. A successful rebuild does not establish how closely the hidden surfaces match the living fox.
