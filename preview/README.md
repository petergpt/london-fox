# Offline 3D viewer

Run `python3 fox.py view 39` from the repository root. Open `build/39/index.html` directly in a browser with WebGPU and hardware acceleration. It holds the selected mesh, fitted poses, lighting tables, shaders and controls in one file. No server, network or Blender installation is needed.

| Action | Control |
| --- | --- |
| Orbit | Drag with one finger or the mouse |
| Pan | Shift-drag or drag with two fingers |
| Zoom | Wheel, pinch, + or − |
| Reset camera | R or double-click |
| Body, face, eyes | 1, 2, 3 on versions 06–39 |
| Play or pause | Space or the playback button |
| Move one frame or one pose | Left and right arrows |
| Move 25 frames | Shift with an arrow |
| Full screen | F, where available |

Versions 01–05 have four head poses. Version 06 has three standing poses. Versions 07–39 play the full movement on a loop. They respect the device’s reduced-motion setting. Opening a page with `#frame=750&view=face` at the end of its address holds the corresponding frame. The face and eyes cameras follow the head as it turns.

**Auto** uses fewer samples during interaction and refines a still when you pause. **Light** lowers the live pixel and fibre count. **High** and **Max** draw the complete packed coat. Max aims for 3,840 pixels on the long edge and 25 passes at rest, within the graphics adapter’s limits. It can run slowly or exceed device memory. Use Auto on smaller devices.

## How it works

1. [The packer](../tools/preview.py) reads the native mesh and the matching [motion track](../tracks/). A vertex takes 24 bytes, a triangle takes 12 and a curved hair guide takes 36. Versions 06–11 use the original reproducible subset of their dense C++ grooms.
2. [The stage](renderer.js) uploads the arrays and interpolates the rig. [The WGSL shader](groom.wgsl) skins the geometry, shades the eyes, grows tapered ribbons and resolves the lit coat. Every version uses the final material renderer, so earlier lighting can differ from the historical studies.
3. [The camera](camera.js) follows recorded body or skull positions. [Playback and input](app.js) drive a single render queue. Paused views accumulate additional samples, and a new input stops the previous refinement.
4. The lighting in `data/` comes from calibration. The four gzip files contain signed 8-bit 3D light fields. `ground.f32` stores the relief grid, and `collar.u32` identifies the 5,054 seam vertices whose skin weights use extra precision in versions 38 and 39. Both numeric files are little-endian.

To try a change to the shader or interface after a successful build, run `python3 tools/preview.py 39` and reload the page. To change the fox itself, edit the selected version's C++ code and rerun `python3 fox.py view 39`. Retain the joint order if you reuse its fitted animation.
