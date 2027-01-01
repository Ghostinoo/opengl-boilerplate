# OpenGL Boilerplate

![Status](https://img.shields.io/badge/status-pre--release-orange)
[![Version](https://img.shields.io/badge/version-v0.1.0-blue)](https://github.com/Ghostinoo/opengl-boilerplate/releases)
[![CI](https://github.com/Ghostinoo/opengl-boilerplate/actions/workflows/ci.yml/badge.svg)](https://github.com/Ghostinoo/opengl-boilerplate/actions/workflows/ci.yml)
[![Tests](https://img.shields.io/badge/tests-354%20checks-brightgreen)](tests/README.md)
[![License](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

[![C++](https://img.shields.io/badge/C%2B%2B-20-blue)](#requirements)
[![OpenGL](https://img.shields.io/badge/OpenGL-4.6%2B-green)](#requirements)
[![Platform](https://img.shields.io/badge/platform-Linux-lightgrey)](#requirements)
[![Build](https://img.shields.io/badge/build-Makefile-yellow)](#build-targets)
[![Docs](https://img.shields.io/badge/docs-API%20%2B%20guides-blue)](docs/README.md)

A small, evolving C++20 / OpenGL 4.6 boilerplate for quickly drawing automation
and robotics projects. Your code owns the simulation state and the time step;
the bundled `gh` helper library owns the OpenGL work: window and context, scene
graph, primitives, mesh loading, cameras, lighting, shaders, buffers and
textures.

> **Status:** Pre-release (`v0.1.0`). Early development; APIs and structure may
> still change before 1.0. Not ready for production use. Runtime rendering
> needs an OpenGL 4.6 capable machine and is not covered by automated tests
> yet.

## What you get

- **Scene layer** — a tree of `RigidNode` frames with geometry `Leaf` objects,
  local/world transforms, parent-child composition and lazy GL resource setup.
- **Geometry** — procedural boxes, spheres, cylinders and planes; polylines,
  line segments and point clouds with explicit `DrawMode`s; OBJ and STL
  import; UVs on primitives and from OBJ `vt`; per-frame vertex updates through
  `DynamicMesh` and buffer sub-data.
- **Cameras and input** — a manual `Camera` (`perspective`, `lookAt`), a
  free-fly controller (WASD, Shift/Ctrl, mouse-look) and a node-follow orbit
  controller (left-drag, scroll zoom), plus keyboard/mouse/scroll input state
  and additive key callbacks.
- **Rendering** — one directional sun plus ambient light, per-leaf colours or
  a 2D texture material (UV scale/offset, colour tint), depth testing, vsync on
  by default (switchable), GLFW error reporting and a GL debug callback in
  non-`NDEBUG` builds. The scene shader draws lines and points unlit.
- **Low-level helpers** — RAII `managers::Window`, `Shader`/`ShaderProgram`,
  `BaseBuffer`/`VBO`/`EBO`/`VAO`, `Uniform`, `Texture` (2D, 8-bit formats),
  in-house math (`Vec2`/`Vec3`/`Vec4`/`Quat`/`Mat4`) and an `AppError` exception
  hierarchy with source locations.
- **Ready-to-read examples and docs** — a minimal and an advanced example plus
  hand-written API documentation for every module.

## How it works

This is a **rendering layer, not a simulator**. You define the system
mathematically, advance it yourself, and map the state to transforms each
frame. The shape of the loop is:

```cpp
managers::Window window(800, 600, "Simulation", false);
Scene scene;
Camera camera;
// Build nodes, leaves, meshes and cameras; set the scene lighting.

while (!window.shouldClose()) {
  // 1. Advance your simulation.
  // 2. Map state to setPosition()/setRotation() on nodes and leaves.
  scene.draw(camera);
  window.update();
}
```

The scene graph and math are CPU-only; `Scene::draw` creates its GL objects on
first use. Declare `managers::Window` before GL objects or a `Scene` so it is
destroyed last. See the [quick start](docs/README.md#quick-start-scene-layer)
and [examples/simple.cpp](examples/simple.cpp) for a complete program.

## Requirements

- Linux with GNU Make (the Makefile currently assumes a POSIX shell and Linux
  link flags)
- C++20 compiler — g++ is the default toolchain (`CXX=`/`CC=` overrides work)
- OpenGL 4.6 capable GPU and drivers (core profile, GLSL 4.60)
- GLFW 3 and OpenGL development files (for example `libglfw3-dev` and
  `libgl-dev` on Debian/Ubuntu)
- GLAD — vendored in `extlib/`
- Optional: `glslangValidator` for shader validation, `clangd` plus
  `compile_flags.txt` for editor tooling

## Quick start

```bash
git clone https://github.com/Ghostinoo/opengl-boilerplate.git
cd opengl-boilerplate

make            # builds bin/app (the demo)
make examples   # builds bin/examples/simple and bin/examples/advanced
```

Run binaries from the repository root — shaders and example assets are loaded
by relative path:

```bash
./bin/app
./bin/examples/simple
./bin/examples/advanced
```

`simple` is the minimal scene-layer program; `advanced` is the full tour. See
[examples/README.md](examples/README.md) for controls and what each shows.

## Examples

| Example | What it shows |
|---|---|
| [simple.cpp](examples/simple.cpp) | Window, scene, camera, a ground plane and a sine-driven pendulum. The best file to read first. |
| [advanced.cpp](examples/advanced.cpp) | Nested rigid nodes, OBJ/STL loading, dynamic meshes, lines/points, three camera modes, a textured ground material and a textured low-level overlay. |

Run `./bin/examples/advanced` and use `1` (free camera), `2` (follow camera) or
`3` (manual camera); `Esc` always quits.

## Documentation

| Document | Contents |
|---|---|
| [docs/README.md](docs/README.md) | API index, quick start and module pages |
| [docs/scene.md](docs/scene.md) | Scene graph, geometry, loaders, cameras, lighting, limits |
| [docs/managers.md](docs/managers.md) | `managers::Window`: lifecycle, input, callbacks, errors |
| [docs/buffers.md](docs/buffers.md) | Buffers, VAOs, attribute formats and usage hints |
| [docs/shaders.md](docs/shaders.md) | Shader and shader-program wrappers |
| [docs/textures.md](docs/textures.md) | Low-level 2D textures |
| [docs/uniform.md](docs/uniform.md) | Uniform setters |
| [docs/math.md](docs/math.md) | Vectors, quaternions and matrices |
| [docs/exceptions.md](docs/exceptions.md) | Error codes and exception classes |
| [docs/conventions.md](docs/conventions.md) | Coding, documentation and commit conventions |
| [CONTRIBUTING.md](CONTRIBUTING.md) | How to set up, verify and submit a change |

## Project layout

| Path | Contents |
|---|---|
| `lib/gh/` | Helper library: public headers and implementation (`scene`, `math`, `buffers`, `shaders`, ...) |
| `src/main.cpp` | Inverted-pendulum demo and reference usage |
| `examples/` | Runnable examples, sample assets and [examples/README.md](examples/README.md) |
| `tests/` | CPU-only test suite (`make test`), fixtures and [tests/README.md](tests/README.md) |
| `shaders/` | GLSL shaders: `scene.*` (scene layer), `textured.*` (advanced overlay), `base.*` (docs examples) |
| `docs/` | Hand-written API and project documentation |
| `extlib/` | Vendored GLAD loader |
| `Makefile` | Build rules (`make`, `make examples`, `make debug`, `make release`, ...) |

Generated files and directories (`build/`, `bin/`, `compile_flags.txt`) are
ignored by git.

## Build targets

| Command | Effect |
|---|---|
| `make` | Build `bin/app` and `compile_flags.txt` (`-Wall -Wextra -std=c++20`, warning-free) |
| `make examples` | Build every `examples/*.cpp` into `bin/examples/<name>` |
| `make test` | Build and run the CPU-only tests in `tests/` (`bin/tests/<name>`) |
| `make run` | Build and run `./bin/app` |
| `make debug` | Clean rebuild with `-g -O0 -DDEBUG` (debug GL context and GL debug output) |
| `make release` | Clean rebuild with `-O2 -DNDEBUG` (no debug context / GL debug callback) |
| `make flags` | Regenerate `compile_flags.txt` for clangd |
| `make clean` | Remove `build/` and `bin/` |

Header dependencies are tracked automatically (`-MMD -MP`), and new `.cpp`
files under `lib/gh/` are picked up by the existing wildcard rules. See
[CONTRIBUTING.md](CONTRIBUTING.md) for the verification checklist.

## Continuous integration and releases

Pushes and pull requests are checked by GitHub Actions
(`.github/workflows/ci.yml`): clean build, examples, CPU tests (`make test`),
shader validation with `glslangValidator`, and `python3 scripts/check_repo.py`
(Markdown links/anchors, line endings, whitespace and code line length).
Hosted runners have no OpenGL 4.6 context, so rendering and GPU smoke runs stay
local.

Preview releases use SemVer tags (`v0.x.y`); `v0.1.0` is the first preview.
Pushing a version tag matching `v*` runs `.github/workflows/release.yml`: it
repeats the clean build and checks and publishes a GitHub Release with a source
archive (`opengl-boilerplate-<tag>-src.tar.gz`) and a SHA-256 checksum.
Maintainers create tags; see [CONTRIBUTING.md](CONTRIBUTING.md).

## Current limitations

Known gaps worth knowing before you build on the library (each module page has
a fuller limits section):

- **Textured materials** — one 2D texture per leaf on triangle geometry (base
  colour multiplied by the texture sample, UV scale/offset). No alpha
  blending/transparency sorting, sRGB decoding, normal maps, multi-material
  OBJ, STL texture coordinates, sampler objects or image file decoding (pixels
  must be generated or loaded into raw bytes yourself); lines/points ignore
  textures.
- **Scene scope** — no node/leaf removal, naming, lookup, visibility or scale;
  no alpha blending/transparency sorting, shadows or specular lighting; lines
  are 1 px and points 3 px, with no grid/axes helper.
- **Geometry** — triangle fans/strips are not supported for triangle meshes;
  OBJ supports `v`/`vt`/`vn`/`f` (no `usemtl` materials or smoothing groups);
  STL normals are recomputed from winding and its UVs default to zero; buffers
  are 32-bit index, indexed-only, with one tightly packed layout per VBO.
- **Window and GL** — one window per process, OpenGL 4.6 core only (no version
  fallback), mouse/scroll input is polled, and GL errors are reported through
  the debug callback rather than `glGetError` checks. All helpers are
  single-threaded.
- **Tooling** — CPU tests (`make test`) and GitHub Actions CI cover the build,
  examples, tests, shader validation and repository checks; rendering and GPU
  smoke runs stay manual, and there is no formatter configuration yet.

## Possible next steps

The implemented defaults are documented and reviewed for `v0.1.0`; the project
remains pre-1.0, so breaking changes are still possible. Beyond the preview,
these are possible directions rather than promises — any substantial work
should start as a discussion in an issue:

- **Build portability** — `pkg-config` discovery for GLFW, debug/release build
  hygiene and optional sanitizer targets.
- **Formatting tooling** — optional `.editorconfig`/`.gitattributes` and
  `.clang-format` aligned with the conventions; deferred for now.
- **Library growth** — optional buffer/geometry features (16-bit indices,
  non-indexed VAOs, custom strides), scene conveniences (visibility, grids and
  axes, camera aspect updates), texture extras (alpha blending, sRGB formats,
  image decoding) only when needed.

## Contributing

Contributions are welcome — bug reports, documentation and example fixes,
small focused improvements and well-scoped features. Start with
[CONTRIBUTING.md](CONTRIBUTING.md) for setup, verification and the pull-request
workflow, and read [docs/conventions.md](docs/conventions.md) for the detailed
coding and documentation rules. For large or public-API-changing work, please
open an issue first so we can agree on the shape of the change.

## License

This project is licensed under the GNU General Public License v3.0 — see
[LICENSE](LICENSE). Contributions are accepted under the same license.
