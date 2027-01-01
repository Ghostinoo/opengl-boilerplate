# Textures

Header: `<gh/textures.hpp>`. Requires a current OpenGL context for every GL
operation (construction, uploads, parameter changes, binding). Scene triangle
leaves can use a `Texture` as their material; the same objects also work
directly with custom shaders.

## Enums

`TextureWrapping` (horizontal = S, vertical = T):

| Value | GL wrap mode |
|---|---|
| `TextureWrapping::Repeat` | `GL_REPEAT` |
| `TextureWrapping::MirroredRepeat` | `GL_MIRRORED_REPEAT` |
| `TextureWrapping::ClampToEdge` | `GL_CLAMP_TO_EDGE` |
| `TextureWrapping::ClampToBorder` | `GL_CLAMP_TO_BORDER` (border color not configurable yet) |

`TextureFilter`:

| Value | GL filter |
|---|---|
| `TextureFilter::Nearest` | `GL_NEAREST` |
| `TextureFilter::Linear` | `GL_LINEAR` |
| `TextureFilter::NearestMipmapNearest` | `GL_NEAREST_MIPMAP_NEAREST` |
| `TextureFilter::LinearMipmapNearest` | `GL_LINEAR_MIPMAP_NEAREST` |
| `TextureFilter::NearestMipmapLinear` | `GL_NEAREST_MIPMAP_LINEAR` |
| `TextureFilter::LinearMipmapLinear` | `GL_LINEAR_MIPMAP_LINEAR` |

Only `Nearest` and `Linear` are valid for the magnification filter.

`TextureFormat` (8-bit normalized unsigned formats; pixels are tightly packed,
row-major, one byte per component):

| Value | GL internal format | Upload format / type | Bytes per pixel |
|---|---|---|---|
| `TextureFormat::Red8` | `GL_R8` | `GL_RED` / `GL_UNSIGNED_BYTE` | 1 |
| `TextureFormat::RedGreen8` | `GL_RG8` | `GL_RG` / `GL_UNSIGNED_BYTE` | 2 |
| `TextureFormat::Rgb8` | `GL_RGB8` | `GL_RGB` / `GL_UNSIGNED_BYTE` | 3 |
| `TextureFormat::Rgba8` | `GL_RGBA8` | `GL_RGBA` / `GL_UNSIGNED_BYTE` | 4 |

## `Texture`

```cpp
class Texture
{
public:
  Texture(int newWidth, int newHeight, TextureFormat newFormat = TextureFormat::Rgba8);
  Texture(int newWidth, int newHeight, TextureFormat newFormat, const void* pixels);
  ~Texture() noexcept;

  Texture(const Texture&) = delete;
  Texture& operator=(const Texture&) = delete;
  Texture(Texture&& other) noexcept;
  Texture& operator=(Texture&& other) noexcept;

  void upload(const void* pixels) const;
  void uploadRegion(
    const void* pixels, int regionX, int regionY, int regionWidth, int regionHeight
  ) const;
  void generateMipmaps() const;

  void setWrapping(TextureWrapping horizontal, TextureWrapping vertical) const;
  void setFiltering(TextureFilter minification, TextureFilter magnification) const;
  void bind(unsigned int unit) const;

  GLuint getID() const noexcept;
  int getWidth() const noexcept;
  int getHeight() const noexcept;
};
```

### Construction

- The 3-argument constructor creates an immutable 2D texture store
  (`glCreateTextures` + `glTextureStorage2D`) with a full mipmap chain
  allocated (`floor(log2(max(width, height))) + 1` levels). Dimensions must be
  positive and the format valid; otherwise it throws
  `exc::textures::TextureCreationError` before touching GL. Content is
  undefined until one of the uploads is called.
- Initial parameters: wrapping `Repeat`/`Repeat`, minification `Linear`,
  magnification `Linear`.
- The 4-argument constructor additionally uploads `pixels` to level 0 (the
  same requirements as `upload` apply).
- Copying is disabled; moving (`noexcept`) transfers the GL name and size.
  A moved-from texture has `getID() == 0`, width and height 0, and can be
  destroyed safely. The destructor deletes the GL texture.

### Methods

| Method | Behavior |
|---|---|
| `upload(pixels)` | Uploads the whole level 0 from tightly packed pixels in the texture's format. `pixels` must not be null (otherwise `TextureUpdateError`). |
| `uploadRegion(pixels, x, y, width, height)` | Uploads a rectangular sub-image to level 0. The origin must be non-negative, the size positive, and the rectangle inside the texture; otherwise `TextureUpdateError`. Pixels cover only the rectangle. |
| `generateMipmaps()` | Calls `glGenerateTextureMipmap` for the whole chain. Call it after uploading level 0. |
| `setWrapping(horizontal, vertical)` | Sets `GL_TEXTURE_WRAP_S` and `GL_TEXTURE_WRAP_T`. |
| `setFiltering(minification, magnification)` | Sets the min and mag filters. Magnification must be `Nearest` or `Linear` (otherwise `TextureUpdateError`). Mipmap minification filters require `generateMipmaps()` first. |
| `bind(unit)` | Binds the texture to texture unit `unit` (`glBindTextureUnit`). |
| `getID()` | GL texture name (0 for a moved-from texture). |
| `getWidth()` / `getHeight()` | Dimensions in pixels. |

Pixels are interpreted in the OpenGL convention: the first row is the bottom
row of the texture (origin bottom-left), no flipping is performed. Images
whose first row is the top (common in image files) must be flipped by the
caller.

### Using textures in the scene

Scene triangle leaves can carry a 2D texture as their material. The leaf holds
a `std::shared_ptr<const Texture>`, so create the texture with
`std::make_shared`, set wrapping/filtering, upload pixels and call
`generateMipmaps()` when using a mipmap filter, then pass it in the leaf options
with optional UV scale/offset:

```cpp
auto grid = std::make_shared<Texture>(64, 64, TextureFormat::Rgba8, pixels.data());
grid->setWrapping(TextureWrapping::Repeat, TextureWrapping::Repeat);
grid->setFiltering(TextureFilter::LinearMipmapLinear, TextureFilter::Linear);
grid->generateMipmaps();

RigidNode& ground = scene.rigid();
ground.add(Primitive::Plane, {
  .color = { 1.0f, 1.0f, 1.0f, 1.0f },
  .size = { 10.0f, 10.0f, 1.0f },
  .texture = grid,
  .uvScale = { 5.0f, 5.0f }
});
```

- UVs come from the geometry: primitives generate them (`Plane`/`Box` 0..1 per
  face, sphere longitude/latitude, cylinder side + planar caps) and the OBJ
  loader reads `vt`; STL and line/point geometry use `(0, 0)`. See
  [UVs and textured materials](scene.md#uvs-and-textured-materials) for the
  exact layouts.
- The scene shader samples `texture(uTexture, uv * uvScale + uvOffset)` and
  multiplies it by the leaf colour as a tint before lighting. Texture alpha is
  ignored (no blending); lines and points stay unlit and ignore textures.
- The renderer binds each leaf's texture to unit 0 and binds a renderer-owned
  1×1 white fallback for untextured leaves. Textures are shared; several leaves
  can reference the same `Texture`.
- Texture data is treated as linear (no sRGB formats); pixels follow the
  bottom-left origin convention above. Mipmap minification filters require
  `generateMipmaps()`.
- [examples/advanced.cpp](../examples/advanced.cpp) textures its ground plane
  with a procedural grid this way and also shows a low-level textured overlay.

### Using it with a custom shader

For custom shaders, or overlay quads outside the scene camera/lighting, use the
low-level shader API (the corner panel in `examples/advanced.cpp` does this):

```glsl
// fragment shader
uniform sampler2D uTexture;
// sample with normalized UV coordinates, e.g. texture(uTexture, uv)
```

```cpp
std::vector<unsigned char> pixels = {
  255,   0,   0, 255,    0, 255,   0, 255,
    0,   0, 255, 255,  255, 255,   0, 255
};

Texture texture(2, 2, TextureFormat::Rgba8, pixels.data());
texture.setWrapping(TextureWrapping::ClampToEdge, TextureWrapping::ClampToEdge);
texture.setFiltering(TextureFilter::Linear, TextureFilter::Linear);
texture.generateMipmaps();

Uniform sampler("uTexture", program);
texture.bind(0);
sampler.set(0);   // sets the sampler uniform to texture unit 0
```

## Errors

| Exception | Raised when |
|---|---|
| `exc::textures::TextureCreationError` | Non-positive dimensions, unsupported format, or GL texture creation returning 0. |
| `exc::textures::TextureUpdateError` | Null upload data, upload region outside the texture (or negative origin/non-positive size), magnification filter that is a mipmap filter. |

All derive from `exc::base::AppError`; see [Exceptions](exceptions.md). GL
errors from invalid enum combinations (e.g. a casted wrapping value) are not
checked by the wrapper; in non-`NDEBUG` builds `managers::Window` enables GL
debug output that prints driver diagnostics to stderr.

## Current limits

- `GL_TEXTURE_2D` only; no arrays, cubemaps, 3D textures or multisample
  textures.
- 8-bit unsigned normalized formats only; no float, integer, depth, sRGB or
  compressed formats.
- No image file decoding (PNG/JPEG/etc.); pass raw pixel data or decode with
  your own code. No unit/axis or pixel-orientation conversion.
- No sampler objects, no border-color setter, no texture unit manager, no
  automatic mipmap generation on upload.
- Scene materials support one 2D texture per leaf on triangle geometry (see
  above); no alpha blending, sRGB formats, normal maps, multi-material OBJ or
  STL texture coordinates. The scene renderer uses texture unit 0.

## Related

- [Uniform](uniform.md) for setting the sampler uniform to the bound unit.
- [Shaders](shaders.md) for custom programs that sample textures.
- [Scene](scene.md) for textured materials, UV layout and geometry.
