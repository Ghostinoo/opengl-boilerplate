# Shaders

Header: `<gh/shaders.hpp>`. Requires a current OpenGL context.

The module has three parts: `ShaderType` selects a GLSL stage, `Shader` owns a
single stage loaded from file(s), and `ShaderProgram` links stages into a
program. `ShaderProgram` is what applications use; `Shader` is the explicit
building block.

## `ShaderType`

| Value | GL stage |
|---|---|
| `ShaderType::Vertex` | `GL_VERTEX_SHADER` |
| `ShaderType::Fragment` | `GL_FRAGMENT_SHADER` |
| `ShaderType::Compute` | `GL_COMPUTE_SHADER` |
| `ShaderType::TessControl` | `GL_TESS_CONTROL_SHADER` |
| `ShaderType::TessEvaluation` | `GL_TESS_EVALUATION_SHADER` |
| `ShaderType::Geometry` | `GL_GEOMETRY_SHADER` |

## `Shader`

```cpp
Shader(ShaderType shaderType, const std::vector<std::string>& toBeCompiledPaths);
Shader(ShaderType shaderType, const std::string& path);
```

Creates the GL shader object and reads every source file (in order) at
construction. A file is stored as one source chunk; compiling is a separate
step (`compile()`), so loading and compiling can fail at different points.
Multiple paths form one GLSL source: only the first file should contain the
`#version` directive. The source is not preprocessed or modified.

| Method | Behavior |
|---|---|
| `GLuint getID() const noexcept` | GL shader name; `0` for an empty or moved-from object. |
| `void compile()` | Compiles the shader. Throws `ShaderCompilationError` with the GL info log on failure. |
| `void attach(GLuint programID)` | Attaches the shader to a program. The shader must be compiled first. |

The class is non-copyable and movable (`noexcept`); a moved-from object is
empty (`getID() == 0`) and can be destroyed safely. The destructor deletes the
shader; if the shader is still attached to a live program, GL flags it for
deletion and releases it when the program is deleted (a linked program keeps
working).

Throws `exc::shaders::ShaderCreationError` if no paths are given, the GL
object cannot be created, or a file cannot be opened/read; throws
`exc::shaders::ShaderCompilationError` for compile failures and for
`attach()` before `compile()`.

## `ShaderProgram`

```cpp
ShaderProgram(std::map<ShaderType, std::vector<std::string>> sources);
```

Builds a program from a map of stage to source files. Exactly one entry per
stage (the map key enforces this); use several paths in one entry for multiple
source files of the same stage. The constructor, in order:

1. creates the GL program;
2. for each stage, creates a `Shader`, compiles it and attaches it;
3. links the program.

If any step fails, the GL program is deleted and the constructor throws. On
success the temporary `Shader` objects are released; the linked program stays
usable.

| Method | Behavior |
|---|---|
| `void use() const` | Makes this program current (`glUseProgram`). Leaves it bound. |
| `GLuint getID() const noexcept` | GL program name. |
| `GLint getAttributeLocation(const std::string& name) const` | Attribute location, or `-1` when the attribute is missing or inactive. |
| `GLint getUniformLocation(const std::string& name) const` | Uniform location, or `-1` when missing or inactive. |

The class is non-copyable and movable (`noexcept`); the destructor deletes
the program. A moved-from object has `getID() == 0`.

Notes:

- An attribute that the compiler optimizes out (unused in the shader) has no
  location. `VBO` therefore throws when a requested attribute name does not
  resolve.
- Declare attribute locations explicitly in GLSL (`layout(location = N) in ...`);
  `VBO` still looks attributes up by name, so the names must match.
- Call `use()` before drawing. `Uniform::set` uses program-uniform DSA
  (`glProgramUniform*`), so setting a uniform does not require the program to
  be current (see [Uniform](uniform.md)).
- The program constructor requires a current context; create it after
  `managers::Window` and destroy it before the window.

## Example

```cpp
#include <gh/shaders.hpp>

ShaderProgram program({
  { ShaderType::Vertex, {"shaders/base.vert"} },
  { ShaderType::Fragment, {"shaders/base.frag"} }
});

program.use();
int posLocation = program.getAttributeLocation("aPos");
```

A matching shader pair:

```glsl
// shaders/base.vert
#version 460 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aColor;

out vec3 vCol;

void main()
{
  gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);
  vCol = aColor;
}
```

```glsl
// shaders/base.frag
#version 460 core

in vec3 vCol;
out vec4 FragColor;

void main()
{
  FragColor = vec4(vCol, 1.0);
}
```

## Errors

| Exception | Raised when |
|---|---|
| `exc::shaders::ShaderCreationError` | No source paths, GL shader/program creation failure, unreadable source file, compiling/attaching an uninitialized shader. |
| `exc::shaders::ShaderCompilationError` | GLSL compile failure, or attaching a shader that was not compiled. |
| `exc::shaders::ShaderProgramLinkingError` | Program link failure. |
| `exc::shaders::LocationNotFoundInProgramError` | An attribute name cannot be resolved (used by `VBO`, not by `ShaderProgram` lookups). |

All derive from `exc::base::AppError`; see [Exceptions](exceptions.md).

## Related

- [Buffers and VAOs](buffers.md) use `ShaderProgram` to resolve attribute names.
- [Window](managers.md) must be initialized to load GLAD before any shader is
  created.
