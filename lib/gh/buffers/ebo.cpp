#include <gh/buffers.hpp>

void EBO::bindToVAO(GLuint vaoID) const
{
  glVertexArrayElementBuffer(vaoID, id);
}
