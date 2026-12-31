#include <gh/scene.hpp>

#include <utility>

#include <gh/exceptions.hpp>

namespace
{

void validateGeometry(
  const std::vector<Vertex>& vertices,
  const std::vector<unsigned int>& indices,
  DrawMode drawMode
)
{
  if (vertices.empty()) {
    throw exc::scene::InvalidSceneArgumentError(
      "Dynamic mesh needs at least one vertex"
    );
  }
  if (indices.empty()) {
    throw exc::scene::InvalidSceneArgumentError(
      "Dynamic mesh needs at least one index"
    );
  }
  if (drawMode == DrawMode::Triangles && indices.size() % 3 != 0) {
    throw exc::scene::InvalidSceneArgumentError(
      "Dynamic triangle mesh index count must be a multiple of 3"
    );
  }
  if (drawMode == DrawMode::Lines && indices.size() % 2 != 0) {
    throw exc::scene::InvalidSceneArgumentError(
      "Dynamic line list index count must be even"
    );
  }
  for (unsigned int index : indices) {
    if (index >= vertices.size()) {
      throw exc::scene::InvalidSceneArgumentError(
        "Dynamic mesh index is out of range"
      );
    }
  }
}

} // namespace

DynamicMesh::DynamicMesh(
  std::vector<Vertex> newVertices,
  std::vector<unsigned int> newIndices,
  DrawMode newDrawMode
)
  : drawMode(newDrawMode)
{
  validateGeometry(newVertices, newIndices, newDrawMode);
  vertices = std::move(newVertices);
  indices = std::move(newIndices);
}

void DynamicMesh::setVertices(std::vector<Vertex> newVertices)
{
  validateGeometry(newVertices, indices, drawMode);
  vertices = std::move(newVertices);
  ++revision;
}

void DynamicMesh::setIndices(std::vector<unsigned int> newIndices)
{
  validateGeometry(vertices, newIndices, drawMode);
  indices = std::move(newIndices);
  ++revision;
}

void DynamicMesh::setGeometry(
  std::vector<Vertex> newVertices,
  std::vector<unsigned int> newIndices
)
{
  validateGeometry(newVertices, newIndices, drawMode);
  vertices = std::move(newVertices);
  indices = std::move(newIndices);
  ++revision;
}

const std::vector<Vertex>& DynamicMesh::getVertices() const
{
  return vertices;
}

const std::vector<unsigned int>& DynamicMesh::getIndices() const
{
  return indices;
}

DrawMode DynamicMesh::getDrawMode() const
{
  return drawMode;
}

std::uint64_t DynamicMesh::getRevision() const
{
  return revision;
}
