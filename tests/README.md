# Tests

CPU-only tests for the `gh` helper library. They need no OpenGL context, no
GPU and no third-party test framework. Build and run them from the repository
root with:

```bash
make test
```

`make test` builds every `tests/*.cpp` into `bin/tests/<name>` and runs each
executable. A test exits non-zero when any check fails, so `make test` fails on
the first failing suite. `make clean` removes the test binaries too.

GitHub Actions runs `make test` together with a clean build, examples, shader
validation and `scripts/check_repo.py` on pushes and pull requests. GPU
rendering still has to be checked locally on an OpenGL 4.6 machine.

## What is covered

| File | Checks |
|---|---|
| [testMath.cpp](testMath.cpp) | Vectors, quaternions, Euler/axis-angle/matrix conversions, `Mat4` factories, `perspective`, `lookAt`, composition. |
| [testGeometry.cpp](testGeometry.cpp) | Primitive factories (counts, bounds, normals, UVs, winding, argument validation), line/point factories, `DynamicMesh` modes, revisions and failed-setter behavior. |
| [testLoaders.cpp](testLoaders.cpp) | OBJ and STL loading, normals, UVs/`vt`, negative indices, fan triangulation, binary/ASCII STL, error paths and messages. |
| [testScene.cpp](testScene.cpp) | Rigid-node hierarchy and leaf world transforms, rotation-setter equivalence, material option getters, scene validation, camera pose/`lookAt`/`setView`, controller setting validation. |
| [testErrors.cpp](testErrors.cpp) | `AppError` hierarchy, error codes and `fullInfo()`, runtime argument validation that works without a GL context. |

Fixtures live in `tests/assets/` (small OBJ/STL files, including one binary
STL). The tests expect to be run from the repository root, which `make test`
does.

## What is not covered

- **Rendering, shaders and GL objects.** Window creation, shader compilation,
  buffers, textures, texture binding/sampling and the scene renderer need an
  OpenGL 4.6 context and are verified manually (run the demo/examples and
  inspect the result). UV generation, `vt` parsing and material option plumbing
  are covered in CPU tests; the GPU binding path is not. Shaders can be
  syntax-checked without a GPU with `glslangValidator`.
- **Camera controller input loops.** `update()` takes a `managers::Window&`;
  their setting validation and camera math are covered, but mouse/keyboard
  driven updates stay manual.
- **Performance.**

`tests/testSupport.hpp` is a small in-house assertion helper (`check`,
`checkNear`, `checkVec2/3/4`, `checkMat4`, `expectError`) using
`std::source_location`; there are no test macros and no external dependency.

## Adding a test

1. Create `tests/test<Area>.cpp` with its own `main()`; include
   `"testSupport.hpp"` and the `<gh/...>` headers you test.
2. Use `test::check`, `test::checkNear`, `test::checkVec3(...)` or
   `test::expectError<Error>(...)`, and return `test::finish("area")` at the
   end.
3. Add fixtures to `tests/assets/` (LF text, binary files are fine) and
   reference them as `tests/assets/<file>`.
4. Run `make test` from the repository root. Add new files to the table above
   and update [docs/conventions.md](../docs/conventions.md) if the testing
   approach changes.

Tests should be deterministic, fast and independent of each other. Do not add
a test framework or GL-context dependency without discussing it first; see
[CONTRIBUTING.md](../CONTRIBUTING.md) and
[docs/conventions.md](../docs/conventions.md).
