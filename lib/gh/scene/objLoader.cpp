#include <gh/scene.hpp>

#include <cctype>
#include <cstddef>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gh/exceptions.hpp>

namespace
{

[[noreturn]] void fail(const std::string& path, std::size_t line, const std::string& message)
{
  throw exc::scene::MeshLoadError(
    "Failed to load OBJ '" + path + "' at line " + std::to_string(line) + ": " + message
  );
}

std::string trim(const std::string& text)
{
  std::size_t begin = 0;
  while (begin < text.size()
         && std::isspace(static_cast<unsigned char>(text[begin]))) {
    ++begin;
  }
  std::size_t end = text.size();
  while (end > begin
         && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
    --end;
  }
  return text.substr(begin, end - begin);
}

int parseIndex(
  const std::string& text,
  std::size_t count,
  const std::string& path,
  std::size_t line,
  const char* what
)
{
  std::size_t consumed = 0;
  int value = 0;
  try {
    value = std::stoi(text, &consumed);
  } catch (const std::exception&) {
    fail(path, line, std::string("invalid ") + what + " index '" + text + "'");
  }
  if (consumed != text.size()) {
    fail(path, line, std::string("invalid ") + what + " index '" + text + "'");
  }
  if (value == 0) {
    fail(path, line, std::string(what) + " index 0 is not valid in OBJ");
  }
  if (value < 0) {
    value = static_cast<int>(count) + value;
  } else {
    value -= 1;
  }
  if (value < 0 || value >= static_cast<int>(count)) {
    fail(path, line, std::string(what) + " index is out of range");
  }
  return value;
}

struct FaceCorner
{
  int vertex = -1;
  int normal = -1;
  int texCoord = -1;
};

FaceCorner parseCorner(
  const std::string& token,
  std::size_t vertexCount,
  std::size_t texCoordCount,
  std::size_t normalCount,
  const std::string& path,
  std::size_t line
)
{
  const std::size_t firstSlash = token.find('/');
  const std::string vertexText = token.substr(0, firstSlash);
  if (vertexText.empty()) {
    fail(path, line, "face corner has no vertex index");
  }

  FaceCorner corner;
  corner.vertex = parseIndex(vertexText, vertexCount, path, line, "vertex");
  if (firstSlash == std::string::npos) {
    return corner;
  }

  const std::size_t secondSlash = token.find('/', firstSlash + 1);
  if (secondSlash == std::string::npos) {
    const std::string uvText = token.substr(firstSlash + 1);
    if (!uvText.empty()) {
      corner.texCoord =
        parseIndex(uvText, texCoordCount, path, line, "texture coordinate");
    }
    return corner;
  }

  if (token.find('/', secondSlash + 1) != std::string::npos) {
    fail(path, line, "face corner has too many components");
  }
  const std::string uvText =
    token.substr(firstSlash + 1, secondSlash - firstSlash - 1);
  if (!uvText.empty()) {
    corner.texCoord =
      parseIndex(uvText, texCoordCount, path, line, "texture coordinate");
  }
  const std::string normalText = token.substr(secondSlash + 1);
  if (!normalText.empty()) {
    corner.normal = parseIndex(normalText, normalCount, path, line, "normal");
  }
  return corner;
}

} // namespace

std::shared_ptr<const Mesh> loadObjMesh(const std::string& path)
{
  std::ifstream file(path);
  if (!file) {
    throw exc::scene::MeshLoadError("Failed to open OBJ file: " + path);
  }

  std::vector<Vec3> positions;
  std::vector<Vec2> texCoords;
  std::vector<Vec3> normals;
  Mesh mesh;
  std::string rawLine;
  std::size_t lineNumber = 0;

  while (std::getline(file, rawLine)) {
    ++lineNumber;
    const std::size_t comment = rawLine.find('#');
    if (comment != std::string::npos) {
      rawLine.erase(comment);
    }
    const std::string line = trim(rawLine);
    if (line.empty()) {
      continue;
    }

    std::istringstream stream(line);
    std::string keyword;
    stream >> keyword;
    if (keyword == "v") {
      float x = 0.0f;
      float y = 0.0f;
      float z = 0.0f;
      if (!(stream >> x >> y >> z)) {
        fail(path, lineNumber, "expected 3 vertex coordinates");
      }
      positions.push_back({ x, y, z });
    } else if (keyword == "vt") {
      float u = 0.0f;
      float v = 0.0f;
      if (!(stream >> u >> v)) {
        fail(path, lineNumber, "expected 2 texture coordinates");
      }
      texCoords.push_back({ u, v });
    } else if (keyword == "vn") {
      float x = 0.0f;
      float y = 0.0f;
      float z = 0.0f;
      if (!(stream >> x >> y >> z)) {
        fail(path, lineNumber, "expected 3 normal components");
      }
      normals.push_back({ x, y, z });
    } else if (keyword == "f") {
      std::vector<FaceCorner> face;
      std::string token;
      while (stream >> token) {
        face.push_back(parseCorner(
          token,
          positions.size(),
          texCoords.size(),
          normals.size(),
          path,
          lineNumber
        ));
      }
      if (face.size() < 3) {
        fail(path, lineNumber, "face needs at least 3 vertices");
      }

      Vec3 faceNormal{};
      for (std::size_t i = 0; i < face.size(); ++i) {
        const Vec3& current = positions[face[i].vertex];
        const Vec3& next = positions[face[(i + 1) % face.size()].vertex];
        faceNormal.x += (current.y - next.y) * (current.z + next.z);
        faceNormal.y += (current.z - next.z) * (current.x + next.x);
        faceNormal.z += (current.x - next.x) * (current.y + next.y);
      }
      faceNormal = normalize(faceNormal);
      if (length(faceNormal) == 0.0f) {
        fail(path, lineNumber, "degenerate face (zero area)");
      }

      for (std::size_t i = 1; i + 1 < face.size(); ++i) {
        const FaceCorner corners[3] = { face[0], face[i], face[i + 1] };
        const unsigned int base =
          static_cast<unsigned int>(mesh.vertices.size());
        for (const FaceCorner& corner : corners) {
          Vec3 normalValue = faceNormal;
          if (corner.normal >= 0) {
            const Vec3 unit = normalize(normals[corner.normal]);
            if (length(unit) > 0.0f) {
              normalValue = unit;
            }
          }
          Vec2 uv{};
          if (corner.texCoord >= 0) {
            uv = texCoords[corner.texCoord];
          }
          mesh.vertices.push_back({
            positions[corner.vertex],
            normalValue,
            uv
          });
        }
        mesh.indices.push_back(base);
        mesh.indices.push_back(base + 1);
        mesh.indices.push_back(base + 2);
      }
    }
  }

  if (file.bad()) {
    throw exc::scene::MeshLoadError("Failed while reading OBJ file: " + path);
  }
  if (mesh.vertices.empty()) {
    throw exc::scene::MeshLoadError("OBJ file contains no faces: " + path);
  }
  return std::make_shared<Mesh>(std::move(mesh));
}
