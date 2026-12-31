#include <gh/buffers.hpp>

#include <gh/exceptions.hpp>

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
  byteSize = other.byteSize;
  other.id = 0;
  other.byteSize = 0;
}

BaseBuffer& BaseBuffer::operator=(BaseBuffer&& other) noexcept
{
  if (this != &other) {
    if (id != 0) {
      glDeleteBuffers(1, &id);
    }
    id = other.id;
    byteSize = other.byteSize;
    other.id = 0;
    other.byteSize = 0;
  }
  return *this;
}

void BaseBuffer::uploadData(const void* data, std::size_t dataSize, BufferUsage usage) const
{
  glNamedBufferData(
    id,
    static_cast<GLsizeiptr>(dataSize),
    data,
    static_cast<GLenum>(usage)
  );
  byteSize = dataSize;
}

void BaseBuffer::updateData(const void* data, std::size_t dataSize, std::size_t offset) const
{
  if (dataSize == 0) {
    return;
  }
  if (data == nullptr) {
    throw exc::buffers::BufferUpdateError("Buffer update data must not be null");
  }
  if (offset > byteSize || dataSize > byteSize - offset) {
    throw exc::buffers::BufferUpdateError(
      "Buffer update range exceeds the buffer size"
    );
  }
  glNamedBufferSubData(
    id,
    static_cast<GLintptr>(offset),
    static_cast<GLsizeiptr>(dataSize),
    data
  );
}
