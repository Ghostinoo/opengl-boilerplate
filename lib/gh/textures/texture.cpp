#include <gh/textures.hpp>

#include <algorithm>
#include <cmath>

#include <gh/exceptions.hpp>

namespace
{

struct PixelLayout
{
  GLenum dataFormat;
  GLenum dataType;
};

PixelLayout pixelLayout(TextureFormat format)
{
  switch (format) {
    case TextureFormat::Red8:
      return { GL_RED, GL_UNSIGNED_BYTE };
    case TextureFormat::RedGreen8:
      return { GL_RG, GL_UNSIGNED_BYTE };
    case TextureFormat::Rgb8:
      return { GL_RGB, GL_UNSIGNED_BYTE };
    case TextureFormat::Rgba8:
      return { GL_RGBA, GL_UNSIGNED_BYTE };
    default:
      throw exc::textures::TextureCreationError("Unsupported texture format");
  }
}

int mipLevelCount(int width, int height)
{
  return static_cast<int>(std::floor(std::log2(std::max(width, height)))) + 1;
}

} // namespace

Texture::Texture(int newWidth, int newHeight, TextureFormat newFormat)
  : width(newWidth), height(newHeight), format(newFormat)
{
  if (!(newWidth > 0) || !(newHeight > 0)) {
    throw exc::textures::TextureCreationError(
      "Texture dimensions must be positive"
    );
  }
  pixelLayout(format);

  glCreateTextures(GL_TEXTURE_2D, 1, &id);
  if (id == 0) {
    throw exc::textures::TextureCreationError("Failed to create texture");
  }
  glTextureStorage2D(
    id,
    mipLevelCount(width, height),
    static_cast<GLenum>(format),
    width,
    height
  );
  glTextureParameteri(id, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTextureParameteri(id, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

Texture::Texture(
  int newWidth,
  int newHeight,
  TextureFormat newFormat,
  const void* pixels
)
  : Texture(newWidth, newHeight, newFormat)
{
  upload(pixels);
}

Texture::~Texture() noexcept
{
  if (id != 0) {
    glDeleteTextures(1, &id);
  }
}

Texture::Texture(Texture&& other) noexcept
{
  id = other.id;
  width = other.width;
  height = other.height;
  format = other.format;
  other.id = 0;
  other.width = 0;
  other.height = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept
{
  if (this != &other) {
    if (id != 0) {
      glDeleteTextures(1, &id);
    }
    id = other.id;
    width = other.width;
    height = other.height;
    format = other.format;
    other.id = 0;
    other.width = 0;
    other.height = 0;
  }
  return *this;
}

void Texture::upload(const void* pixels) const
{
  if (pixels == nullptr) {
    throw exc::textures::TextureUpdateError("Texture upload data must not be null");
  }
  const PixelLayout layout = pixelLayout(format);
  glTextureSubImage2D(
    id,
    0,
    0,
    0,
    width,
    height,
    layout.dataFormat,
    layout.dataType,
    pixels
  );
}

void Texture::uploadRegion(
  const void* pixels,
  int regionX,
  int regionY,
  int regionWidth,
  int regionHeight
) const
{
  if (pixels == nullptr) {
    throw exc::textures::TextureUpdateError("Texture upload data must not be null");
  }
  if (regionX < 0 || regionY < 0 || regionWidth <= 0 || regionHeight <= 0) {
    throw exc::textures::TextureUpdateError(
      "Texture upload region must have a non-negative origin and positive size"
    );
  }
  if (regionX + regionWidth > width || regionY + regionHeight > height) {
    throw exc::textures::TextureUpdateError(
      "Texture upload region exceeds the texture bounds"
    );
  }
  const PixelLayout layout = pixelLayout(format);
  glTextureSubImage2D(
    id,
    0,
    regionX,
    regionY,
    regionWidth,
    regionHeight,
    layout.dataFormat,
    layout.dataType,
    pixels
  );
}

void Texture::generateMipmaps() const
{
  glGenerateTextureMipmap(id);
}

void Texture::setWrapping(TextureWrapping horizontal, TextureWrapping vertical) const
{
  glTextureParameteri(id, GL_TEXTURE_WRAP_S, static_cast<GLint>(horizontal));
  glTextureParameteri(id, GL_TEXTURE_WRAP_T, static_cast<GLint>(vertical));
}

void Texture::setFiltering(
  TextureFilter minification,
  TextureFilter magnification
) const
{
  if (magnification != TextureFilter::Nearest
      && magnification != TextureFilter::Linear) {
    throw exc::textures::TextureUpdateError(
      "Magnification filter must be Nearest or Linear"
    );
  }
  glTextureParameteri(
    id,
    GL_TEXTURE_MIN_FILTER,
    static_cast<GLint>(minification)
  );
  glTextureParameteri(
    id,
    GL_TEXTURE_MAG_FILTER,
    static_cast<GLint>(magnification)
  );
}

void Texture::bind(unsigned int unit) const
{
  glBindTextureUnit(unit, id);
}
