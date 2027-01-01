#include <gh/scene.hpp>

#include <bit>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <gh/exceptions.hpp>

namespace
{

std::uint32_t readUint32(std::ifstream& file)
{
  unsigned char bytes[4] = { 0, 0, 0, 0 };
  file.read(reinterpret_cast<char*>(bytes), 4);
  return static_cast<std::uint32_t>(bytes[0])
    | (static_cast<std::uint32_t>(bytes[1]) << 8)
    | (static_cast<std::uint32_t>(bytes[2]) << 16)
    | (static_cast<std::uint32_t>(bytes[3]) << 24);
}

float readFloat(std::ifstream& file)
{
  return std::bit_cast<float>(readUint32(file));
}

void addTriangle(Mesh& mesh, const Vec3& a, const Vec3& b, const Vec3& c)
{
  Vec3 normal = normalize(cross(b - a, c - a));
  if (length(normal) == 0.0f) {
    return;
  }
  const unsigned int base = static_cast<unsigned int>(mesh.vertices.size());
  mesh.vertices.push_back({ a, normal, { 0.0f, 0.0f } });
  mesh.vertices.push_back({ b, normal, { 0.0f, 0.0f } });
  mesh.vertices.push_back({ c, normal, { 0.0f, 0.0f } });
  mesh.indices.push_back(base);
  mesh.indices.push_back(base + 1);
  mesh.indices.push_back(base + 2);
}

std::shared_ptr<const Mesh> loadBinaryStl(
  std::ifstream& file,
  std::uint32_t triangleCount,
  const std::string& path
)
{
  Mesh mesh;
  mesh.vertices.reserve(static_cast<std::size_t>(triangleCount) * 3);
  mesh.indices.reserve(static_cast<std::size_t>(triangleCount) * 3);
  for (std::uint32_t triangle = 0; triangle < triangleCount; ++triangle) {
    readFloat(file);
    readFloat(file);
    readFloat(file);
    const Vec3 a{ readFloat(file), readFloat(file), readFloat(file) };
    const Vec3 b{ readFloat(file), readFloat(file), readFloat(file) };
    const Vec3 c{ readFloat(file), readFloat(file), readFloat(file) };
    unsigned char attributeBytes[2] = { 0, 0 };
    file.read(reinterpret_cast<char*>(attributeBytes), 2);
    if (!file) {
      throw exc::scene::MeshLoadError(
        "Failed while reading binary STL file: " + path
      );
    }
    addTriangle(mesh, a, b, c);
  }
  if (mesh.vertices.empty()) {
    throw exc::scene::MeshLoadError("STL file contains no triangles: " + path);
  }
  return std::make_shared<Mesh>(std::move(mesh));
}

std::shared_ptr<const Mesh> loadAsciiStl(
  const std::string& content,
  const std::string& path
)
{
  std::istringstream stream(content);
  std::string token;
  Mesh mesh;
  while (stream >> token) {
    if (token != "facet") {
      continue;
    }

    std::string normalWord;
    float normalX = 0.0f;
    float normalY = 0.0f;
    float normalZ = 0.0f;
    if (!(stream >> normalWord >> normalX >> normalY >> normalZ)
        || normalWord != "normal") {
      throw exc::scene::MeshLoadError(
        "Invalid ASCII STL facet normal in " + path
      );
    }

    std::string outerWord;
    std::string loopWord;
    if (!(stream >> outerWord >> loopWord)
        || outerWord != "outer" || loopWord != "loop") {
      throw exc::scene::MeshLoadError(
        "Invalid ASCII STL outer loop in " + path
      );
    }

    Vec3 points[3];
    for (int i = 0; i < 3; ++i) {
      std::string vertexWord;
      float x = 0.0f;
      float y = 0.0f;
      float z = 0.0f;
      if (!(stream >> vertexWord >> x >> y >> z) || vertexWord != "vertex") {
        throw exc::scene::MeshLoadError(
          "Invalid ASCII STL vertex in " + path
        );
      }
      points[i] = { x, y, z };
    }

    std::string endLoopWord;
    std::string endFacetWord;
    if (!(stream >> endLoopWord >> endFacetWord)
        || endLoopWord != "endloop" || endFacetWord != "endfacet") {
      throw exc::scene::MeshLoadError(
        "Invalid ASCII STL facet ending in " + path
      );
    }
    addTriangle(mesh, points[0], points[1], points[2]);
  }

  if (mesh.vertices.empty()) {
    throw exc::scene::MeshLoadError("STL file contains no triangles: " + path);
  }
  return std::make_shared<Mesh>(std::move(mesh));
}

} // namespace

std::shared_ptr<const Mesh> loadStlMesh(const std::string& path)
{
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file) {
    throw exc::scene::MeshLoadError("Failed to open STL file: " + path);
  }
  const std::streamoff fileSize = file.tellg();
  if (fileSize < 0) {
    throw exc::scene::MeshLoadError(
      "Failed to determine STL file size: " + path
    );
  }
  file.seekg(0, std::ios::beg);

  if (fileSize >= 84) {
    char header[80];
    file.read(header, 80);
    const std::uint32_t triangleCount = readUint32(file);
    const std::streamoff binarySize =
      84 + static_cast<std::streamoff>(triangleCount) * 50;
    if (file && fileSize == binarySize) {
      return loadBinaryStl(file, triangleCount, path);
    }
  }

  file.clear();
  file.seekg(0, std::ios::beg);
  const std::string content{
    std::istreambuf_iterator<char>(file),
    std::istreambuf_iterator<char>()
  };
  if (file.bad()) {
    throw exc::scene::MeshLoadError("Failed while reading STL file: " + path);
  }
  return loadAsciiStl(content, path);
}
