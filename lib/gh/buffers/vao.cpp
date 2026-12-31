#include <gh/buffers.hpp>

#include <utility>

VAO::VAO(
  const ShaderProgram& shaderProgram,
  const std::vector<VertexBufferConfig>& vboConstructors,
  const BufferData& eboData
)
{
  glCreateVertexArrays(1, &id);
  try {
    GLuint bindingIndex = 0;

    for (const auto& vbo : vboConstructors) {
      vbos.emplace_back(shaderProgram, vbo.attributes);
      VBO& vboRef = vbos.back();
      vboRef.uploadData(vbo.bufferData.data, vbo.bufferData.size, vbo.bufferData.usage);
      vboRef.bindToVAO(id, bindingIndex);
      vboRef.enableAttributes(id);
      bindingIndex++;
    }

    ebo.uploadData(eboData.data, eboData.size, eboData.usage);
    ebo.bindToVAO(id);
  } catch (...) {
    // A throwing VBO (e.g. unknown attribute) must not leak the new VAO;
    // the already-built vbos/ebo members clean themselves up.
    if (id != 0) {
      glDeleteVertexArrays(1, &id);
      id = 0;
    }
    throw;
  }
}

VAO::VAO(VAO&& other) noexcept
  : id(other.id),
    vbos(std::move(other.vbos)),
    ebo(std::move(other.ebo))
{
  other.id = 0;
}

VAO& VAO::operator=(VAO&& other) noexcept
{
  if (this != &other) {
    if (id != 0) {
      glDeleteVertexArrays(1, &id);
    }
    id = other.id;
    vbos = std::move(other.vbos);
    ebo = std::move(other.ebo);
    other.id = 0;
  }
  return *this;
}

VAO::~VAO() noexcept
{
  if (id != 0) {
    glDeleteVertexArrays(1, &id);
  }
}
