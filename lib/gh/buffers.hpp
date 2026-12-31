#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <glad/glad.h>

#include <gh/shaders.hpp>

enum class BufferDataType
{
  Float = GL_FLOAT,
  Double = GL_DOUBLE,
  Byte = GL_BYTE,
  UnsignedByte = GL_UNSIGNED_BYTE,
  Short = GL_SHORT,
  UnsignedShort = GL_UNSIGNED_SHORT,
  Int = GL_INT,
  UnsignedInt = GL_UNSIGNED_INT,
  HalfFloat = GL_HALF_FLOAT,
  Fixed = GL_FIXED,
  IntPacked = GL_INT_2_10_10_10_REV,
  UnsignedIntPacked = GL_UNSIGNED_INT_2_10_10_10_REV
};

enum class BufferUsage
{
  StaticDraw = GL_STATIC_DRAW,
  DynamicDraw = GL_DYNAMIC_DRAW,
  StreamDraw = GL_STREAM_DRAW
};

class BaseBuffer
{
protected:
  GLuint id = 0;
  mutable std::size_t byteSize = 0;

public:
  BaseBuffer();

  BaseBuffer(const BaseBuffer& other) = delete;
  BaseBuffer& operator=(const BaseBuffer& other) = delete;
  BaseBuffer(BaseBuffer&& other) noexcept;
  BaseBuffer& operator=(BaseBuffer&& other) noexcept;
  ~BaseBuffer() noexcept;

  void uploadData(const void* data, std::size_t dataSize, BufferUsage usage) const;
  void updateData(const void* data, std::size_t dataSize, std::size_t offset = 0) const;

  std::size_t getSize() const noexcept
  {
    return byteSize;
  }

  GLuint getID() const noexcept
  {
    return id;
  }
};

class VBO : public BaseBuffer
{
public:
  struct Attribute
  {
    std::string name;
    BufferDataType type = BufferDataType::Float;
    int count = 1; // range [1, 4]
    bool normalized = false;
    bool keepAsInteger = false;
  };

  VBO(const ShaderProgram& shaderProgram, const std::vector<Attribute>& attributes);

  void bindToVAO(GLuint vaoID, GLuint bindingIndex) const;
  void enableAttributes(GLuint vaoID) const;

private:
  enum class FormatKind
  {
    Float,
    Integer,
    Double
  };

  struct RawAttribute
  {
    int count = 0;
    GLenum type = 0;
    bool normalized = false;
    GLuint offset = 0;
    FormatKind format = FormatKind::Float;
    GLuint location = 0;
  };

  std::vector<RawAttribute> attributes;
  GLsizei stride = 0;
};

class EBO : public BaseBuffer
{
public:
  using BaseBuffer::BaseBuffer;
  void bindToVAO(GLuint vaoID) const;
};

class VAO
{
private:
  GLuint id = 0;
  std::vector<VBO> vbos;
  EBO ebo;

public:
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

  VAO(
    const ShaderProgram& shaderProgram,
    const std::vector<VertexBufferConfig>& vboConstructors,
    const BufferData& eboData
  );
  ~VAO() noexcept;

  VAO(const VAO& other) = delete;
  VAO& operator=(const VAO& other) = delete;
  VAO(VAO&& other) noexcept;
  VAO& operator=(VAO&& other) noexcept;

  void bind() const
  {
    glBindVertexArray(id);
  }

  GLuint getID() const noexcept
  {
    return id;
  }

  const EBO& getEBO() const
  {
    return ebo;
  }

  const std::vector<VBO>& getVBOs() const
  {
    return vbos;
  }
};
