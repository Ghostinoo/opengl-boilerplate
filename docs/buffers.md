# Buffers and VAOs

Header: `<gh/buffers.hpp>`. Requires a current OpenGL context. The wrappers use
Direct State Access for setup and updates; drawing uses a bound VAO.

Ownership: `BaseBuffer`, `VBO`, `EBO` and `VAO` own their GL objects, are
non-copyable and movable (`noexcept`), and delete their GL objects on
destruction. Destroy them while the context is still current (declare them
after the `managers::Window` that owns it). Data passed to constructors is
copied into GL memory immediately; the source arrays only need to live for the
call.

## `BufferDataType`

`VBO::Attribute::type` selects how components are stored and interpreted.

| Value | GL type | Bytes per component |
|---|---|---|
| `BufferDataType::Float` | `GL_FLOAT` | 4 |
| `BufferDataType::Double` | `GL_DOUBLE` | 8 |
| `BufferDataType::Byte` | `GL_BYTE` | 1 |
| `BufferDataType::UnsignedByte` | `GL_UNSIGNED_BYTE` | 1 |
| `BufferDataType::Short` | `GL_SHORT` | 2 |
| `BufferDataType::UnsignedShort` | `GL_UNSIGNED_SHORT` | 2 |
| `BufferDataType::Int` | `GL_INT` | 4 |
| `BufferDataType::UnsignedInt` | `GL_UNSIGNED_INT` | 4 |
| `BufferDataType::HalfFloat` | `GL_HALF_FLOAT` | 2 |
| `BufferDataType::Fixed` | `GL_FIXED` | 4 |
| `BufferDataType::IntPacked` | `GL_INT_2_10_10_10_REV` | 4 total for 4 components |
| `BufferDataType::UnsignedIntPacked` | `GL_UNSIGNED_INT_2_10_10_10_REV` | 4 total for 4 components |

Packed types require `count == 4` and always occupy one 4-byte word.
`keepAsInteger` selects the integer vertex format
(`glVertexArrayAttribIFormat`) for the integer types `Byte` through
`UnsignedInt`; other types ignore it. `Double` uses
`glVertexArrayAttribLFormat`. `normalized` applies to the float format.

## `BufferUsage`

Upload usage hint (`glNamedBufferData`), mapped to the corresponding GL usage
value:

| Value | GL usage |
|---|---|
| `BufferUsage::StaticDraw` | `GL_STATIC_DRAW` |
| `BufferUsage::DynamicDraw` | `GL_DYNAMIC_DRAW` |
| `BufferUsage::StreamDraw` | `GL_STREAM_DRAW` |

## `BaseBuffer`

```cpp
BaseBuffer();                       // creates the GL buffer
void uploadData(const void* data, std::size_t dataSize, BufferUsage usage) const;
void updateData(const void* data, std::size_t dataSize, std::size_t offset = 0) const;
std::size_t getSize() const noexcept;
GLuint getID() const noexcept;
```

`uploadData` calls `glNamedBufferData`: it reallocates the buffer store and
copies `dataSize` bytes from `data`, recording the new size (`getSize()`).
`usage` is a `BufferUsage` hint (`StaticDraw`, `DynamicDraw` or `StreamDraw`).

`updateData` calls `glNamedBufferSubData`: it writes `dataSize` bytes at byte
`offset` into the existing store without reallocating. A zero `dataSize` is a
no-op. It throws `exc::buffers::BufferUpdateError` when `data` is null with a
non-zero size, or when `offset + dataSize` exceeds the recorded buffer size.

## `VBO`

```cpp
struct Attribute
{
  std::string name;
  BufferDataType type = BufferDataType::Float;
  int count = 1;              // 1..4
  bool normalized = false;
  bool keepAsInteger = false;
};

VBO(const ShaderProgram& shaderProgram, const std::vector<Attribute>& attributes);
void bindToVAO(GLuint vaoID, GLuint bindingIndex) const;
void enableAttributes(GLuint vaoID) const;
```

A `VBO` is one buffer whose attributes are laid out tightly, in descriptor
order: attribute offsets are cumulative from zero and the stride is the sum of
all attribute sizes. Several attributes in one `VBO` are therefore interleaved
per vertex. Use separate `VBO`s (separate entries in the VAO configuration) for
separate arrays such as positions and colors.

At construction each attribute `name` is resolved against the linked shader
program with `getAttributeLocation`. A missing or inactive attribute throws
`exc::shaders::LocationNotFoundInProgramError`; a count outside 1..4 throws
`exc::buffers::InvalidVertexAttribute`; packed types with a count other than 4
throw the same exception. `bindToVAO` and `enableAttributes` are normally
called by `VAO`; they are public for manual vertex-array setup.

## `EBO`

```cpp
void bindToVAO(GLuint vaoID) const;
```

An element (index) buffer; inherits `BaseBuffer` (so it is created by its
constructor and filled with `uploadData`). `bindToVAO` attaches it to a VAO as
the element buffer. The index type used in `glDrawElements` must match the
element type stored in the buffer (`GL_UNSIGNED_INT` with `unsigned int`
indices in the demo).

## `VAO`

```cpp
struct BufferData
{
  const void* data = nullptr;
  std::size_t size = 0;
  BufferUsage usage = BufferUsage::StaticDraw;
};

struct VertexBufferConfig
{
  std::vector<VBO::Attribute> attributes;
  BufferData bufferData;
};

VAO(const ShaderProgram& shaderProgram,
    const std::vector<VertexBufferConfig>& vboConstructors,
    const BufferData& eboData);

void bind() const;
GLuint getID() const noexcept;
const EBO& getEBO() const;
const std::vector<VBO>& getVBOs() const;
```

Construction creates the VAO, then for every vertex-buffer configuration
creates a `VBO` (binding index equals its position in the vector), uploads its
data, binds it to the VAO, defines the attribute formats and enables the
attributes. Finally it uploads `eboData` into the VAO's EBO and attaches it.
A VAO always has an EBO: the wrapper supports indexed drawing only. If any
step throws, the GL VAO is deleted and the already-created buffers clean
themselves up.

`bind()` binds the VAO for drawing. The class is non-copyable and movable;
moving transfers the VAO and its `VBO`s/`EBO` without re-creating GL objects.

## Example

```cpp
const float vertices[] = {
  -0.5f, -0.5f, 0.0f,
   0.5f, -0.5f, 0.0f,
   0.0f,  0.5f, 0.0f
};
const float colors[] = {
  1.0f, 0.0f, 0.0f,
  0.0f, 1.0f, 0.0f,
  0.0f, 0.0f, 1.0f
};
const unsigned int indices[] = { 0, 1, 2 };

const std::vector<VAO::VertexBufferConfig> vboConfigs = {
  {
    .attributes = { { "aPos", BufferDataType::Float, 3 } },
    .bufferData = { vertices, sizeof(vertices), BufferUsage::StaticDraw }
  },
  {
    .attributes = { { "aColor", BufferDataType::Float, 3 } },
    .bufferData = { colors, sizeof(colors), BufferUsage::StaticDraw }
  }
};
const VAO::BufferData eboConfig = {
  indices, sizeof(indices), BufferUsage::StaticDraw
};

ShaderProgram program({
  { ShaderType::Vertex, {"shaders/base.vert"} },
  { ShaderType::Fragment, {"shaders/base.frag"} }
});
VAO vao(program, vboConfigs, eboConfig);

// render loop
program.use();
vao.bind();
glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_INT, nullptr);
```

The shader must declare the attributes and use them, otherwise they are
inactive and resolution fails. The demo shaders use
`layout(location = 0) in vec3 aPos;` and `layout(location = 1) in vec3 aColor;`.

## Errors

| Exception | Raised when |
|---|---|
| `exc::shaders::LocationNotFoundInProgramError` | An attribute name in a `VBO` descriptor does not resolve in the shader program. |
| `exc::buffers::InvalidVertexAttribute` | Attribute count is outside 1..4, or a packed type does not have 4 components. |
| `exc::buffers::BufferTypeNotSupported` | Unreachable through the public enum; guards an unknown `BufferDataType` value. |
| `exc::buffers::BufferUpdateError` | `updateData` was given null data, or a range that does not fit in the buffer. |

All derive from `exc::base::AppError`; see [Exceptions](exceptions.md).

## Current limits

- Indexed drawing only; there is no non-indexed VAO path.
- One tightly packed layout per VBO; no custom stride, padding or per-attribute
  offsets.
- `uploadData` reallocates each time; use `updateData` for partial in-place
  writes.
- The scene layer's interleaved `Vertex` VBO uses `aPos`, `aNormal` and `aUV`;
  VBO attributes are arbitrary, and `examples/advanced.cpp` also sets up its
  own `aPos`/`aUV` layout.
