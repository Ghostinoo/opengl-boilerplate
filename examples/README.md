# Examples

Runnable API examples. Build them from the repository root with:

```bash
make examples
```

Then run from the repository root (shaders and assets are loaded by relative
path):

```bash
./bin/examples/scene_tour
./bin/examples/textured_quad
```

Both need an OpenGL 4.6 capable GPU/drivers. `make` (without `examples`) still
builds only the main demo `./bin/app`; `make clean` removes the example
binaries too.

## `scene_tour`

Shows the high-level scene layer:

- RAII `managers::Window` setup (default vsync, error/debug reporting) and
  clean shutdown;
- `Scene` background/sun/ambient settings, `Camera` perspective and `lookAt`;
- a rigid-node hierarchy: ground plane, stand, a rotating arm with a sphere at
  its tip, loaded OBJ (`examples/assets/cube.obj`) and STL
  (`examples/assets/tetra.stl`) props, and a `DynamicMesh` quad whose vertices
  change every frame;
- line/point primitives: a closed ground ring (`makeLineMesh`), colored
  coordinate axes (`makeLineSegmentsMesh`) and a point cloud
  (`makePointCloudMesh`);
- all three camera modes, switched at runtime:
  - `1` — free camera: `W`/`A`/`S`/`D`, `Shift` up, `Ctrl` down, mouse look;
    the cursor is captured while in this mode;
  - `2` — follow camera on the arm node: left-drag orbits (drag down raises the
    camera), scroll wheel zooms;
  - `3` — fixed manual camera (`lookAt` pose);
  - `Esc` quits.

The camera mode is printed to stdout when it changes. The example computes
`dt` with `std::chrono::steady_clock` and passes it to the free-camera
controller.

## `textured_quad`

Shows the low-level path and the texture module:

- `ShaderProgram` with `shaders/textured.vert` / `shaders/textured.frag`;
- one interleaved VBO (`aPos` + `aUV`), EBO and `VAO`;
- `Texture` from raw RGBA8 pixels, `uploadRegion` to replace a 2x2 block,
  `setWrapping`, `setFiltering`, `generateMipmaps`, `bind(0)`;
- `Uniform` setting the sampler uniform to texture unit 0;
- plain `glClear`/`glDrawElements` render loop.

The scene layer does not sample textures yet; this example is the reference for
using `Texture` with custom shaders until textured scene materials exist.
