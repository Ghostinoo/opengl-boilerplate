#include <gh/buffers.hpp>

BaseBuffer::BaseBuffer()
{
  glCreateBuffers(1, &id);
}

BaseBuffer::~BaseBuffer() noexcept
{
  if (id != 0) {
    glDeleteBuffers(1, &id);
  }
}

BaseBuffer::BaseBuffer(BaseBuffer&& other) noexcept
{
  id = other.id;
  other.id = 0;
}

BaseBuffer& BaseBuffer::operator=(BaseBuffer&& other) noexcept
{
  if (this != &other) {
    if (id != 0) {
      glDeleteBuffers(1, &id);
    }
    id = other.id;
    other.id = 0;
  }
  return *this;
}

void BaseBuffer::uploadData(const void* data, std::size_t size, GLenum usage) const
{
  glNamedBufferData(id, static_cast<GLsizeiptr>(size), data, usage);
}
