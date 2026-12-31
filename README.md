# OpenGL Boilerplate

![Status](https://img.shields.io/badge/status-work%20in%20progress-orange)
![C++](https://img.shields.io/badge/C%2B%2B-20-blue)
![OpenGL](https://img.shields.io/badge/OpenGL-4.6%2B-green)
![Build](https://img.shields.io/badge/build-Makefile-yellow)

A small, evolving OpenGL boilerplate for quickly drawing automation projects
(e.g. robots). It bundles a custom helper library (`gh`) with math, a scene
layer (rigid nodes, geometry leaves, primitives, lines/points, OBJ/STL
loading, cameras and basic sun lighting) and lower-level helpers for shaders,
buffers, textures and a RAII window.

> **Status:** Early development. APIs and structure may change. Not ready for production use.

## Overview

This project is a rendering layer: the application computes its state and
draws it with the helpers here. The simulation model and its time step stay in
application code. The library provides window/context setup, GLSL shader
loading, buffer/VAO creation, math, the scene layer and an exception hierarchy.
The scene layer covers rigid-node transforms, procedural primitives
(box/sphere/cylinder/plane plus lines and point clouds), one directional sun
plus ambient light and manual/free/follow cameras. Textures are available
through the low-level `Texture` wrapper; the scene shader does not sample
them yet.

## Requirements

- C++20 compiler (g++ is the default toolchain)
- OpenGL 4.6 capable GPU/drivers
- GLFW3
- GLAD (included in `extlib/`)
- Make

## Documentation

API documentation lives in [docs/README.md](docs/README.md).

## Layout

| Path | Contents |
|---|---|
| `lib/gh/` | Helper library: scene, math, buffers, shaders, textures, window, exceptions |
| `src/` | Main demo (`main.cpp`, inverted pendulum) |
| `examples/` | Runnable API examples and sample assets (`make examples`) |
| `shaders/` | GLSL shaders (`scene.*`, `textured.*`, `base.*`) |
| `docs/` | Hand-written API documentation |
| `extlib/` | GLAD |

For a complete walkthrough see the [quick start](docs/README.md#quick-start-scene-layer)
and the [examples](examples/README.md).

## Build

```bash
make
./bin/app
```

Run `./bin/app` from the repository root: shaders are loaded from `shaders/`.

## Examples

```bash
make examples
./bin/examples/simple
./bin/examples/advanced
```

`simple` is the minimal scene-layer program to start from; `advanced` is the
full tour (scene graph, loaders, dynamic geometry, lines/points, camera modes
and a textured low-level overlay). See [examples/README.md](examples/README.md)
for controls and what each example shows. Run them from the repository root;
both need OpenGL 4.6.

## TODO

- [x] Makefile build setup
- [x] Window creation
- [x] OpenGL context initialization
- [x] Basic buffer and vertices handling
- [x] Basic shader handling
- [x] Math helpers (vectors, quaternions, matrices)
- [x] Uniform handling
- [x] Basic textures handling
- [x] Scene layer basics (rigid nodes, primitives, sun lighting, manual camera)
- [x] Camera controllers (free-fly, node-follow, static node-like camera)
- [x] Window input state (keys, mouse, scroll, cursor capture)
- [x] Dynamic geometry updates (buffer sub-data)
- [x] OBJ and STL mesh loaders
- [x] Line and point primitives
- [x] Simple and advanced API examples
- [x] RAII window, default vsync and multiple key callbacks
- [x] GLFW error reporting and debug-build GL debug output
- [ ] Textured materials in the scene layer
- [ ] A lot of things

## License
See the LICENSE file for details.
