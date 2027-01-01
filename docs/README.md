# API documentation

The `gh` helper library wraps the OpenGL work used by the boilerplate. Your
application owns the simulation state and the render loop; these helpers own
the GL objects. The scene layer is the quickest way to draw a simulation; the
lower-level modules remain available for custom rendering.

## Modules

| Page | What it covers |
|---|---|
| [Scene](scene.md) | `Scene`, `RigidNode`, `Leaf`, `Mesh`/`DynamicMesh`, primitives, lines/points, OBJ/STL loaders, `Camera`, camera controllers, sun lighting |
| [Math](math.md) | `Vec2`, `Vec3`, `Vec4`, `Quat`, `Mat4` |
| [Uniform](uniform.md) | `Uniform` (scalar, vector and matrix uniform setters) |
| [Textures](textures.md) | `Texture` (2D), `TextureFormat`, `TextureFilter`, `TextureWrapping` |
| [Shaders](shaders.md) | `Shader`, `ShaderProgram`, `ShaderType` |
| [Buffers and VAOs](buffers.md) | `BaseBuffer`, `VBO`, `EBO`, `VAO`, `BufferDataType`, `BufferUsage` |
| [Window](managers.md) | `managers::Window` (GLFW window, GL context, input, error reporting) |
| [Exceptions](exceptions.md) | `AppError`, error codes and domain exceptions |

See the limits sections in the module pages for current scene, camera and
texture limitations. The scene shader does not sample textures yet.

Runnable usage examples live in [examples/README.md](../examples/README.md)
(build with `make examples`).

CPU-only tests live in [tests/README.md](../tests/README.md) and run with
`make test`.

Continuous integration and tag-triggered source releases are configured in
`.github/workflows/` and described in the [README](../README.md#continuous-integration-and-releases).

Contributor guides: [CONTRIBUTING.md](../CONTRIBUTING.md) for setup, workflow
and verification, and [conventions.md](conventions.md) for the coding and
documentation rules.

## Quick start (scene layer)

Complete minimal program (the runnable version is
[examples/simple.cpp](../examples/simple.cpp)):

```cpp
#include <chrono>
#include <cmath>
#include <iostream>

#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>
#include <gh/scene.hpp>

int main()
{
  try {
    managers::Window window(800, 600, "My window", false);

    Scene scene;
    Camera camera;
    camera.setPerspective(1.04719755f, 800.0f / 600.0f, 0.1f, 100.0f);
    camera.lookAt({ 3.0f, 3.0f, 2.5f }, { 0.0f, 0.0f, 1.0f });

    RigidNode& pendulum = scene.rigid();
    pendulum.setPosition({ 0.0f, 0.0f, 1.5f });
    pendulum.add(Primitive::Cylinder, {
      .color = { 0.65f, 0.65f, 0.65f, 1.0f },
      .position = { 0.0f, 0.0f, -0.5f },
      .radius = 0.05f,
      .height = 1.0f
    });
    pendulum.add(Primitive::Sphere, {
      .color = { 1.0f, 0.5f, 0.1f, 1.0f },
      .position = { 0.0f, 0.0f, -1.0f },
      .radius = 0.12f
    });

    RigidNode& ground = scene.rigid();
    ground.add(Primitive::Plane, {
      .color = { 0.25f, 0.27f, 0.30f, 1.0f },
      .size = { 8.0f, 8.0f, 1.0f }
    });

    const auto startTime = std::chrono::steady_clock::now();
    while (!window.shouldClose()) {
      const float elapsed = std::chrono::duration<float>(
        std::chrono::steady_clock::now() - startTime
      ).count();
      const float angle = 0.5f * std::sin(elapsed);
      pendulum.setRotation(Quat::fromAxisAngle({ 0.0f, 1.0f, 0.0f }, angle));

      scene.draw(camera);
      window.update();
    }
  } catch (const exc::base::AppError& e) {
    std::cerr << e.fullInfo() << std::endl;
    return -1;
  }

  return 0;
}
```

Rules that hold for every module:

- Construct `managers::Window` before any GL object or `Scene`. It is RAII:
  declare it before the objects that use GL so it is destroyed after them;
  exceptions unwind and close it automatically.
- The scene graph and math are CPU-only; `Scene` creates its GL objects on the
  first `draw`, and `Texture`/shader/buffer objects need the context created by
  `Window`.
- Shader paths are relative to the working directory; run from the repository
  root. The scene uses `shaders/scene.vert` and `shaders/scene.frag`.
- All helpers are single-threaded. Resource-owning types are non-copyable and
  movable unless documented otherwise; scene nodes/leaves never move.
- Failures are thrown as `exc::base::AppError` subclasses (see
  [Exceptions](exceptions.md)).

## Building

```bash
make
./bin/app
```

See the top-level `README.md` for requirements and status.
