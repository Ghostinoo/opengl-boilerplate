# OpenGL Boilerplate

![Status](https://img.shields.io/badge/status-work%20in%20progress-orange)
![C++](https://img.shields.io/badge/C%2B%2B-20-blue)
![OpenGL](https://img.shields.io/badge/OpenGL-4.6%2B-green)
![Build](https://img.shields.io/badge/build-Makefile-yellow)

A small, evolving OpenGL boilerplate for quickly drawing automation projects
(e.g. robots). It bundles a custom helper library (`gh`) with basic
abstractions for shaders, buffers and window management.

> **Status:** Early development. APIs and structure may change. Not ready for production use.

## Overview

This project is a rendering layer: the application computes its state and
draws it with the helpers here. The simulation model and its time step stay in
application code. The library currently provides window/context setup, GLSL
shader loading, buffer/VAO creation and an exception hierarchy. A scene layer
(rigid-node transforms, primitives, cameras, basic lighting) is planned.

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

## TODO

- [x] Makefile build setup
- [x] Window creation
- [x] OpenGL context initialization
- [x] Basic buffer and vertices handling
- [x] Basic shader handling
- [x] Math helpers (vectors, quaternions, matrices)
- [x] Uniform handling
- [ ] Basic textures handling
- [ ] Scene layer (transforms, primitives, cameras, lighting)
- [ ] A lot of things

## License
See the LICENSE file for details.
