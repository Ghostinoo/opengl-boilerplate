# Uniform

Header: `<gh/helpers/uniform.hpp>`. Requires a current OpenGL context to
construct and set (all operations reach the GL). Uses the math types from
`<gh/math.hpp>`.

`Uniform` caches a linked program's uniform location and submits values with
the Direct State Access entry points (`glProgramUniform*`). You do **not** need
to call `ShaderProgram::use()` before `set()`.

```cpp
class Uniform
{
public:
  Uniform(const std::string& name, const ShaderProgram& shaderProgram);

  void set(float value) const;
  void set(int value) const;
  void set(bool value) const;
  void set(const Vec2& value) const;
  void set(const Vec3& value) const;
  void set(const Vec4& value) const;
  void set(const Mat4& value) const;
};
```

## Construction

The constructor resolves `name` in the linked program and stores both the
program name and the uniform location. If the uniform does not exist or was
optimized out (inactive), it throws
`exc::shaders::LocationNotFoundInProgramError`. This failure is detected once
at construction, not on every frame.

```cpp
ShaderProgram program({
  { ShaderType::Vertex, {"shaders/scene.vert"} },
  { ShaderType::Fragment, {"shaders/scene.frag"} }
});

Uniform model("uModel", program);
Uniform color("uColor", program);
```

## Setters

| Setter | GL call | GLSL type |
|---|---|---|
| `set(float)` | `glProgramUniform1f` | `float` |
| `set(int)` | `glProgramUniform1i` | `int` |
| `set(bool)` | `glProgramUniform1i` (0/1) | `bool` or `int` |
| `set(const Vec2&)` | `glProgramUniform2f` | `vec2` |
| `set(const Vec3&)` | `glProgramUniform3f` | `vec3` |
| `set(const Vec4&)` | `glProgramUniform4f` | `vec4` |
| `set(const Mat4&)` | `glProgramUniformMatrix4fv` (`transpose = GL_FALSE`) | `mat4` |

The matrix is submitted column-major from `Mat4::elements`. Choose the setter
matching the GLSL uniform's type; a mismatched type is an OpenGL state error
(the wrapper does not convert between types).

```cpp
model.set(Mat4::translation(pivot) * Mat4::rotation(tilt));
color.set(Vec4{ 1.0f, 0.5f, 0.0f, 1.0f });
```

## Lifetime and rules

- A `Uniform` holds the GL program name; the `ShaderProgram` must stay alive
  (and not be moved or destroyed) for as long as the `Uniform` is used. The
  wrapper does not own the program.
- Uniforms do not need the program to be current for `set()`, but drawing still
  needs `program.use()`.
- `set()` has no return value; if GL rejects the value type, the error is only
  visible through GL error checking or the debug output enabled in
  non-`NDEBUG` builds by `managers::Window`.
- Only the types listed above are supported: no uniform arrays, no
  `unsigned int`/`double`/`mat3`. Texture samplers are set as ints with
  `set(int)` (texture unit), see [Textures](textures.md).

## Errors

| Exception | Raised when |
|---|---|
| `exc::shaders::LocationNotFoundInProgramError` | The name is not an active uniform of the program at construction. |

## Related

- [Shaders](shaders.md) for program creation and `getUniformLocation`.
- [Math](math.md) for the value types accepted by the setters.
