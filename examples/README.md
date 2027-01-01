# Examples

Two runnable examples, one minimal and one full API tour. Build them from the
repository root with:

```bash
make examples
```

Then run from the repository root (shaders and assets are loaded by relative
path):

```bash
./bin/examples/simple
./bin/examples/advanced
```

Both need an OpenGL 4.6 capable GPU/drivers and run with vsync enabled (the
window default). `make` (without `examples`) still builds only the main demo
`./bin/app`; `make clean` removes the example binaries too. Errors are printed
with their source location through `exc::base::AppError::fullInfo()`.

## `simple`

The smallest complete scene-layer program (~80 lines). Start here.

- `managers::Window` (RAII), `Scene`, `Camera` perspective + `lookAt`.
- A ground plane and a two-node pendulum: a rigid node holding a rod cylinder
  and a bob sphere.
- A per-frame simulation step (`std::chrono` + sine) mapped to
  `pendulum.setRotation(Quat::fromAxisAngle(...))`, then `scene.draw(camera)`
  and `window.update()`.
- Fixed manual camera; `Esc` quits.

It intentionally uses no controllers, loaders, dynamic meshes or textures.

## `advanced`

The full tour, combining the high-level scene layer and the low-level API.

- **Scene and lighting**: background, sun direction/colour and ambient
  settings; a ground plane with a tiled procedural grid `Texture`, stand, and
  a nested rigid-node hierarchy — an arm pivot node holding the cylinder rod,
  with a child wrist node at the tip carrying the bob sphere and a small tool
  box that rotates on its own.
- **Loaded meshes**: `loadObjMesh("examples/assets/cube.obj")` and
  `loadStlMesh("examples/assets/tetra.stl")` attached as ordinary leaves.
- **Dynamic geometry**: a `DynamicMesh` ground quad whose width changes every
  frame, and a dynamic `LineStrip` trail following the arm tip.
- **Lines and points**: a closed ground ring (`makeLineMesh`), coloured
  coordinate axes (`makeLineSegmentsMesh`), and a 3D point cloud
  (`makePointCloudMesh`).
- **Camera modes**, switched at runtime:
  - `1` — free camera: `W`/`A`/`S`/`D`, `Shift` up, `Ctrl` down, mouse look;
    the cursor is captured in this mode;
  - `2` — follow camera on the arm node: left-drag orbits (drag down raises the
    camera), scroll wheel zooms;
  - `3` — fixed manual camera (`lookAt`);
  - `Esc` quits (always, without replacing the key handling).
- **Low-level path and textures**: a small textured panel in the top-right
  corner drawn after the scene with `ShaderProgram`
  (`shaders/textured.vert`/`shaders/textured.frag`), an interleaved `VBO`
  (`aPos` + `aUV`), `EBO`, `VAO`, `Texture` (RGBA8 pixels, `uploadRegion`,
  wrapping/filtering, mipmaps) and a sampler `Uniform`. Depth testing is
  disabled around the overlay and re-enabled afterwards.

The camera mode is printed to stdout when it changes; controls are printed at
startup. `dt` comes from `std::chrono::steady_clock`; stale cursor/scroll
deltas are discarded when switching camera modes. The ground plane uses the
scene material API (UVs, tiling `Texture`, tint), while the corner panel is
clip-space geometry drawn with the low-level path, independent of the scene
camera.
