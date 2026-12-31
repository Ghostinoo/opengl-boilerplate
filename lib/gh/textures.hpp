#pragma once

#include <glad/glad.h>

enum class TextureWrapping
{
  Repeat = GL_REPEAT,
  MirroredRepeat = GL_MIRRORED_REPEAT,
  ClampToEdge = GL_CLAMP_TO_EDGE,
  ClampToBorder = GL_CLAMP_TO_BORDER
};

enum class TextureFilter
{
  Nearest = GL_NEAREST,
  Linear = GL_LINEAR,
  NearestMipmapNearest = GL_NEAREST_MIPMAP_NEAREST,
  LinearMipmapNearest = GL_LINEAR_MIPMAP_NEAREST,
  NearestMipmapLinear = GL_NEAREST_MIPMAP_LINEAR,
  LinearMipmapLinear = GL_LINEAR_MIPMAP_LINEAR
};

enum class TextureFormat
{
  Red8 = GL_R8,
  RedGreen8 = GL_RG8,
  Rgb8 = GL_RGB8,
  Rgba8 = GL_RGBA8
};

class Texture
{
private:
  GLuint id = 0;
  GLsizei width = 0;
  GLsizei height = 0;
  TextureFormat format = TextureFormat::Rgba8;

public:
  Texture(int newWidth, int newHeight, TextureFormat newFormat = TextureFormat::Rgba8);
  Texture(
    int newWidth,
    int newHeight,
    TextureFormat newFormat,
    const void* pixels
  );
  ~Texture() noexcept;

  Texture(const Texture&) = delete;
  Texture& operator=(const Texture&) = delete;
  Texture(Texture&& other) noexcept;
  Texture& operator=(Texture&& other) noexcept;

  void upload(const void* pixels) const;
  void uploadRegion(
    const void* pixels,
    int regionX,
    int regionY,
    int regionWidth,
    int regionHeight
  ) const;
  void generateMipmaps() const;

  void setWrapping(TextureWrapping horizontal, TextureWrapping vertical) const;
  void setFiltering(TextureFilter minification, TextureFilter magnification) const;
  void bind(unsigned int unit) const;

  GLuint getID() const noexcept
  {
    return id;
  }

  int getWidth() const noexcept
  {
    return width;
  }

  int getHeight() const noexcept
  {
    return height;
  }
};
