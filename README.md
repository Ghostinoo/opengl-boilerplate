# OpenGL Boilerplate

![Status](https://img.shields.io/badge/status-work%20in%20progress-orange)
![C++](https://img.shields.io/badge/C%2B%2B-20-blue)
![OpenGL](https://img.shields.io/badge/OpenGL-4.6%2B-green)
![Build](https://img.shields.io/badge/build-Makefile-yellow)

A small, evolving OpenGL boilerplate for quickly drawing automation projects
(e.g. robots). It bundles a custom helper library (`gh`) with math, a scene
layer (rigid nodes, geometry leaves, primitives, a manual camera and basic sun
lighting) and lower-level helpers for shaders, buffers and window management.

> **Status:** Early development. APIs and structure may change. Not ready for production use.

## Overview

This project is a rendering layer: the application computes its state and
draws it with the helpers here. The simulation model and its time step stay in
application code. The library provides window/context setup, GLSL shader
loading, buffer/VAO creation, math, the scene layer and an exception hierarchy.
The scene layer covers rigid-node transforms, procedural primitives
(box/sphere/cylinder/plane), one directional sun plus ambient light and a
manual camera. Camera controllers and textures are still to come.

## Requirements

- C++20 compiler (g++ is the default toolchain)
- OpenGL 4.6 capable GPU/drivers
- GLFW3
- GLAD (included in `extlib/`)
- Make

## Documentation

API documentation lives in [docs/README.md](docs/README.md).

## Build

```bash
make
./bin/app
```

Run `./bin/app` from the repository root: shaders are loaded from `shaders/`.

## Examples

```bash
make examples
./bin/examples/scene_tour
./bin/examples/textured_quad
```

See [examples/README.md](examples/README.md) for controls and what each example
shows. Run them from the repository root; both need OpenGL 4.6.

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
- [ ] Textured materials in the scene layer
- [ ] A lot of things

## License
See the LICENSE file for details.
