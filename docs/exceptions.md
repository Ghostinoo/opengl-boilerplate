# Exceptions

Header: `<gh/exceptions.hpp>` aggregates all domain headers. Every library
failure is reported by throwing a subclass of `exc::base::AppError`.

## `exc::base::AppError`

```cpp
class AppError : public std::runtime_error
{
public:
  explicit AppError(
    const std::string& message,
    AppErrorCode code,
    std::source_location loc = std::source_location::current()
  );

  const std::source_location& getLocation() const noexcept;
  AppErrorCode getCode() const noexcept;
  std::string fullInfo() const;
};
```

- `message` is the human-readable failure description (`what()`).
- `code` is one of the `AppErrorCode` values below.
- `loc` defaults to the throw site thanks to `std::source_location::current()`;
  derived exception constructors expose the same defaulted parameter.
- `getLocation()` returns that source location.
- `getCode()` returns the error code.
- `fullInfo()` returns `message [file:line]` for logging at the application
  boundary.

Catch at the application boundary:

```cpp
try {
  // initialize window, load shaders, build buffers, run the loop
} catch (const exc::base::AppError& e) {
  std::cerr << e.fullInfo() << std::endl;
  return -1;
}
```

The library never catches its own `AppError`; it unwinds and cleans up
partially built objects (constructors delete what they created before throwing).

## Error codes and exception classes

| `AppErrorCode` | Value | Exception class |
|---|---|---|
| `GLFW_INITIALIZATION_FAILED` | `0x0000` | `exc::gl::GLFWInitializationError` |
| `GLFW_ISNT_INITIALIZED` | `0x0001` | `exc::gl::GLFWNotInitialized` |
| `INVALID_WINDOW_ARGUMENT` | `0x0002` | `exc::gl::InvalidWindowArgumentError` |
| `GLAD_INITIALIZATION_FAILED` | `0x0100` | `exc::gl::GLADInitializationError` |
| `BUFFER_TYPE_NOT_SUPPORTED` | `0x0200` | `exc::buffers::BufferTypeNotSupported` |
| `INVALID_VERTEX_ATTRIBUTE` | `0x0201` | `exc::buffers::InvalidVertexAttribute` |
| `BUFFER_UPDATE_ERROR` | `0x0202` | `exc::buffers::BufferUpdateError` |
| `SHADER_CREATION_ERROR` | `0x0300` | `exc::shaders::ShaderCreationError` |
| `SHADER_COMPILATION_ERROR` | `0x0301` | `exc::shaders::ShaderCompilationError` |
| `SHADER_PROGRAM_LINKING_ERROR` | `0x0302` | `exc::shaders::ShaderProgramLinkingError` |
| `LOCATION_NOT_FOUND_IN_PROGRAM` | `0x0303` | `exc::shaders::LocationNotFoundInProgramError` |
| `TEXTURE_CREATION_ERROR` | `0x0400` | `exc::textures::TextureCreationError` |
| `TEXTURE_UPDATE_ERROR` | `0x0401` | `exc::textures::TextureUpdateError` |
| `INVALID_SCENE_ARGUMENT` | `0x0500` | `exc::scene::InvalidSceneArgumentError` |
| `MESH_LOAD_ERROR` | `0x0501` | `exc::scene::MeshLoadError` |

All exception classes take `(const std::string& message, std::source_location
loc = std::source_location::current())`. Ranges are reserved per domain: GL
`0x00xx`, buffers `0x02xx`, shaders `0x03xx`, textures `0x04xx`, scene
`0x05xx`.

### `exc::gl` — `<gh/exceptions/gl.hpp>`

- `GLFWInitializationError` — a `managers::Window` already exists, GLFW
  initialization failed, or window creation failed; the message includes the
  last GLFW error description.
- `InvalidWindowArgumentError` — zero window width/height, null window name, or
  an empty key callback.
- `GLFWNotInitialized` — a method was called on a moved-from
  `managers::Window`.
- `GLADInitializationError` — GLAD failed to load the GL function pointers
  during `managers::Window` construction.

### `exc::buffers` — `<gh/exceptions/buffers.hpp>`

- `BufferTypeNotSupported` — an attribute type is not handled.
- `InvalidVertexAttribute` — attribute component count outside 1..4, or a packed
  type without 4 components.
- `BufferUpdateError` — `BaseBuffer::updateData` received null data or a range
  that exceeds the buffer size.

### `exc::shaders` — `<gh/exceptions/shaders.hpp>`

- `ShaderCreationError` — shader/program object creation failure, empty source
  list, unreadable shader file, or operating on an uninitialized shader.
- `ShaderCompilationError` — GLSL compile failure, or attaching a shader before
  compiling it.
- `ShaderProgramLinkingError` — program link failure.
- `LocationNotFoundInProgramError` — an attribute/uniform name was not found in
  the linked program (used by `VBO` and `Uniform`).

### `exc::textures` — `<gh/exceptions/textures.hpp>`

- `TextureCreationError` — non-positive texture dimensions, unsupported
  format, or GL texture creation failure.
- `TextureUpdateError` — null upload data, upload region outside the texture,
  or a magnification filter that is not `Nearest`/`Linear`.

### `exc::scene` — `<gh/exceptions/scene.hpp>`

- `InvalidSceneArgumentError` — non-positive primitive dimensions or too few
  segments, a null/empty leaf mesh, invalid camera perspective arguments, or a
  degenerate `Camera::lookAt` (coincident eye/target, up parallel to the view
  direction).
- `MeshLoadError` — an OBJ/STL file cannot be opened, is malformed, or
  contains no usable triangles.

## Adding a new exception

1. Pick the next free value in the matching domain range in
   `lib/gh/exceptions/base.hpp`.
2. Add a `<What>Error` class deriving from `exc::base::AppError` to the domain
   header, following the existing pattern (message + defaulted
   `source_location`, base constructor receives the code).
3. Throw it at the failure point; include the offending name/path/value in the
   message.
4. Document the condition on the relevant API page and in this table.

## Current limits

- GL error checking is not automatic: only conditions validated by the wrappers
  are reported. In non-`NDEBUG` builds `managers::Window` installs a GL debug
  callback that prints driver diagnostics to stderr.
- No exception is thrown from destructors or move operations.
