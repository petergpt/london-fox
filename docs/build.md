# Build and view a fox

[London Fox](../README.md) · [Version gallery](../versions/README.md) · [Verification](verification.md)

Use a terminal in the repository root, where [fox.py](../fox.py) lives. The native generator needs Python 3.9 or newer, a C++17 compiler and libpng with its headers on a little-endian machine. Install `pkg-config` so the build can locate libpng. The viewer and motion tools also use NumPy.

The reference build uses Apple Clang 21 on Apple silicon. The skin weights are fitted to a particular vertex order. Small differences in floating-point maths can change the mesh and break that correspondence. See [the verification notes](verification.md) to compare your build.

## Install the tools

**macOS**

If the Apple command line tools are missing, run `xcode-select --install` and finish the installer. Then use Homebrew.

```sh
brew install python pkg-config libpng
```

**Debian or Ubuntu**

```sh
sudo apt update
sudo apt install build-essential clang pkg-config libpng-dev python3 python3-venv
export CXX=clang++
```

**Optional viewer and motion tools**

```sh
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install numpy
```

When returning to the project, activate the environment again with `. .venv/bin/activate`.

## Pick a version

```sh
python3 fox.py list
python3 fox.py render 1
python3 fox.py view 39
```

The first render makes four portraits. The last command builds the full fox and writes one local HTML file with the viewer, model and movement. Open `build/39/index.html` in a browser with WebGPU enabled. You can move that file to another computer on its own.

| Command | Result |
| --- | --- |
| `python3 fox.py build 39` | Compile the C++ generator |
| `python3 fox.py render 39` | Render the native stills in `build/39/work/` |
| `python3 fox.py model 39` | Write `build/39/model.raw` and `build/39/model.raw.charts.csv` |
| `python3 fox.py view 39` | Generate the model and package `build/39/index.html` |
| `python3 tools/tracks.py verify` | Verify all 39 stored motion tracks |
| `python3 tools/tracks.py extract 39 --out build/39/motion.bin` | Write the [binary motion data](../tracks/README.md) |

The number in an output path always has two digits. Versions 01–05 produce `front.png`, `three.png`, `side.png` and `yawn.png`. Versions 06–39 produce `stand-front.png`, `stand-side.png`, `stand-turn.png` and `stand-rear.png`. Rendering a body also writes the native mesh.

For the first five versions, `render` compiles the original portrait program. The `model` and `view` commands use [a small exporter](../tools/portrait.cpp) with the same head construction code. Versions 06–39 already have a mesh exporter in each `fox.cpp`.

## Viewer controls

| Action | Control |
| --- | --- |
| Orbit | Drag |
| Pan | Shift and drag, or drag with two fingers |
| Zoom | Scroll, pinch or press + / − |
| Play or pause | Space |
| Step one frame | Left or right arrow |
| Step 25 frames | Shift and left or right arrow |
| Body, face, eyes | 1, 2, 3 |
| Reset camera | R or double-click |
| Full screen | F |

Animated versions start playing unless your device asks for reduced motion. Use **Sit**, **Bow**, **Sniff**, **Listen** or **Yawn** to pause on a pose. For an exact close-up, append `#frame=764&view=eyes` to the file address and reload. The [frame guide](model.md#where-to-look) lists more moments to try.

**Auto** adapts the resolution as you move. Use **Light** for slower devices. **High** and **Max** target 2,560 and 3,840 pixels on the longer side, subject to your device’s limits. Pause and let the image settle for the most detailed view.

## Try an edit

Open [`rim39.hpp`](../versions/39/src/rim39.hpp#L25) and find the calculation of `count` in `rim39::grow`. In your working copy, change `436.f` to `218.f` and run `python3 fox.py view 39` again. The new build has fewer fine hairs along the outer ears. Compare the face at **Listen** and restore the original value when you finish.

The build checks the headers for changes and recompiles as needed. Set `CXX` to select a particular compiler, for example `CXX=clang++ python3 fox.py build 39`. Keep the joint layout and skin topology intact when using the supplied tracks and weights.

## If something goes wrong

- **Missing compiler or headers.** Check `c++ --version` and `pkg-config --cflags --libs libpng`. A runtime copy of libpng alone does not provide `png.h`.
- **Soft tissue weights do not match this mesh.** Check for local changes to the body geometry and try the reference compiler. The build stops when the fitted weights no longer match the generated skin.
- **Missing NumPy.** Activate the environment and run `python3 -m pip show numpy` in the same terminal as `fox.py`.
- **WebGPU unavailable.** Check that the browser has hardware acceleration enabled. The native PNG renderer runs on the CPU and works without WebGPU.
- **Different shades or fur density.** The C++ renderer and browser use different shading. The gallery also includes older lighting revisions. Compare the geometry and pose before judging colour.

To inspect the final build, start with the [source map and file layout](model.md).
