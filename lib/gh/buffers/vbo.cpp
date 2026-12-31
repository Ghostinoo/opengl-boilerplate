#include <gh/buffers.hpp>

#include <cstddef>

#include <glad/glad.h>

#include <gh/exceptions.hpp>

namespace
{

struct AttributeTypeInfo
{
  GLenum type;
  std::size_t size;          // bytes per component (packed types handled separately)
  bool integerCapable;       // may use glVertexArrayAttribIFormat when keepAsInteger
  bool isDouble;             // must use glVertexArrayAttribLFormat
};

AttributeTypeInfo attributeTypeInfo(BufferDataType type)
{
  switch (type) {
    case BufferDataType::Float:
      return { static_cast<GLenum>(type), sizeof(float), false, false };
    case BufferDataType::Double:
      return { static_cast<GLenum>(type), sizeof(double), false, true };
    case BufferDataType::Byte:
    case BufferDataType::UnsignedByte:
      return { static_cast<GLenum>(type), sizeof(unsigned char), true, false };
    case BufferDataType::Short:
    case BufferDataType::UnsignedShort:
      return { static_cast<GLenum>(type), sizeof(unsigned short), true, false };
    case BufferDataType::HalfFloat:
      return { static_cast<GLenum>(type), sizeof(unsigned short), false, false };
    case BufferDataType::Int:
    case BufferDataType::UnsignedInt:
      return { static_cast<GLenum>(type), sizeof(unsigned int), true, false };
    case BufferDataType::Fixed:
      return { static_cast<GLenum>(type), sizeof(unsigned int), false, false };
    case BufferDataType::IntPacked:
    case BufferDataType::UnsignedIntPacked:
      // One 4-byte word holding all four packed components.
      return { static_cast<GLenum>(type), sizeof(unsigned int), false, false };
    default:
      throw exc::buffers::BufferTypeNotSupported("Unsupported buffer data type");
  }
}

bool isPackedType(BufferDataType type)
{
  return type == BufferDataType::IntPacked || type == BufferDataType::UnsignedIntPacked;
}

} // namespace

VBO::VBO(const ShaderProgram& shaderProgram, const std::vector<Attribute>& attributeDefinitions)
{
  attributes.reserve(attributeDefinitions.size());
  GLuint offset = 0;

  for (const auto& attr : attributeDefinitions) {
    if (attr.count < 1 || attr.count > 4) {
      throw exc::buffers::InvalidVertexAttribute("Attribute count must be in range [1, 4]");
    }

    const AttributeTypeInfo info = attributeTypeInfo(attr.type);
    const bool packed = isPackedType(attr.type);
    if (packed && attr.count != 4) {
      throw exc::buffers::InvalidVertexAttribute(
        "Packed attribute '" + attr.name + "' must have exactly 4 components"
      );
    }

    const GLint location = shaderProgram.getAttributeLocation(attr.name);
    if (location < 0) {
      throw exc::shaders::LocationNotFoundInProgramError(
        "Vertex attribute '" + attr.name + "' was not found in the linked shader program"
      );
    }

    RawAttribute raw{};
    raw.count = attr.count;
    raw.type = info.type;
    raw.normalized = attr.normalized;
    raw.offset = offset;
    raw.location = static_cast<GLuint>(location);

    if (info.isDouble) {
      raw.format = FormatKind::Double;
    } else if (info.integerCapable && attr.keepAsInteger) {
      raw.format = FormatKind::Integer;
    } else {
      raw.format = FormatKind::Float;
    }

    attributes.push_back(raw);

    offset += packed
      ? static_cast<GLuint>(sizeof(unsigned int))
      : static_cast<GLuint>(attr.count) * static_cast<GLuint>(info.size);
  }

  stride = static_cast<GLsizei>(offset);
}

void VBO::bindToVAO(GLuint vaoID, GLuint bindingIndex) const
{
  glVertexArrayVertexBuffer(vaoID, bindingIndex, id, 0, stride);
  for (const auto& attr : attributes) {
    switch (attr.format) {
      case FormatKind::Float:
        glVertexArrayAttribFormat(
          vaoID, attr.location, attr.count, attr.type, attr.normalized, attr.offset
        );
        glVertexArrayAttribBinding(vaoID, attr.location, bindingIndex);
        break;
      case FormatKind::Integer:
        glVertexArrayAttribIFormat(
          vaoID, attr.location, attr.count, attr.type, attr.offset
        );
        glVertexArrayAttribBinding(vaoID, attr.location, bindingIndex);
        break;
      case FormatKind::Double:
        glVertexArrayAttribLFormat(
          vaoID, attr.location, attr.count, attr.type, attr.offset
        );
        glVertexArrayAttribBinding(vaoID, attr.location, bindingIndex);
        break;
    }
  }
}

void VBO::enableAttributes(GLuint vaoID) const
{
  for (const auto& attr : attributes) {
    glEnableVertexArrayAttrib(vaoID, attr.location);
  }
}
