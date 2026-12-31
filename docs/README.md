# API documentation

The `gh` helper library wraps the low-level OpenGL work used by the
boilerplate. Your application owns the simulation state and the render loop;
these helpers own the GL objects.

## Modules

| Page | What it covers |
|---|---|
| [Shaders](shaders.md) | `Shader`, `ShaderProgram`, `ShaderType` |
| [Buffers and VAOs](buffers.md) | `BaseBuffer`, `VBO`, `EBO`, `VAO`, `BufferDataType` |
| [Window](managers.md) | `managers::window` (GLFW window and GL context) |
| [Math](math.md) | `Vec2`, `Vec3`, `Vec4`, `Quat`, `Mat4` |
| [Uniform](uniform.md) | `Uniform` (scalar, vector and matrix uniform setters) |
| [Exceptions](exceptions.md) | `AppError`, error codes and domain exceptions |

Not implemented yet (do not use): `Texture` is an empty placeholder. The
planned scene layer (rigid nodes, primitives, cameras, lighting) is not part of
this API yet.

## Quick start

Required order for a typical program, abridged from `src/main.cpp` (the
`vboConfigs`/`eboConfig` descriptor tables are defined there):

```cpp
#include <iostream>

#include <gh/buffers.hpp>
#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>
#include <gh/shaders.hpp>

int main()
{
  try {
    managers::window::init(800, 600, "My window", true);

    ShaderProgram program({
      { ShaderType::Vertex, {"shaders/base.vert"} },
      { ShaderType::Fragment, {"shaders/base.frag"} }
    });

    VAO vao(program, vboConfigs, eboConfig);

    while (!managers::window::shouldClose()) {
      glClearColor(0.2f, 0.4f, 0.6f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);

      program.use();
      vao.bind();
      glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);

      managers::window::update();
    }
  } catch (const exc::base::AppError& e) {
    std::cerr << e.fullInfo() << std::endl;
    return -1;
  }

  managers::window::destroy();
  return 0;
}
```

Rules that hold for every module:

- A current OpenGL context is required before constructing any GL object.
  Create the window first and destroy GL objects before the window.
- Shader paths are relative to the working directory; run from the repository
  root. The demo uses `shaders/base.vert` and `shaders/base.frag`.
- All helpers are single-threaded and non-copyable where they own a GL object;
  owning types are movable.
- Failures are thrown as `exc::base::AppError` subclasses (see
  [Exceptions](exceptions.md)).

## Building

```bash
make
./bin/app
```

See the top-level `README.md` for requirements and status.
