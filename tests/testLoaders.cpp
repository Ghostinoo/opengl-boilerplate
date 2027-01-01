#include <cmath>
#include <string>
#include <vector>

#include "testSupport.hpp"

#include <gh/exceptions.hpp>
#include <gh/scene.hpp>

int main()
{
  const std::string assetDir = "tests/assets/";

  const std::shared_ptr<const Mesh> quad = loadObjMesh(assetDir + "quad.obj");
  test::check(quad->drawMode == DrawMode::Triangles, "OBJ loader returns triangle geometry");
  test::check(quad->vertices.size() == 6, "OBJ quad: 6 vertices");
  test::check(quad->indices.size() == 6, "OBJ quad: 6 indices");
  test::check(quad->indices == std::vector<unsigned int>{ 0, 1, 2, 3, 4, 5 },
    "OBJ quad: fan-triangulated indices");
  test::checkVec3(quad->vertices[0].position, { 0.0f, 0.0f, 0.0f }, "OBJ quad vertex 0");
  test::checkVec3(quad->vertices[1].position, { 1.0f, 0.0f, 0.0f }, "OBJ quad vertex 1");
  test::checkVec3(quad->vertices[2].position, { 1.0f, 1.0f, 0.0f }, "OBJ quad vertex 2");
  test::checkVec3(quad->vertices[5].position, { 0.0f, 1.0f, 0.0f }, "OBJ quad vertex 5");
  test::checkVec2(quad->vertices[0].uv, { 0.0f, 0.0f }, "OBJ quad UV 0");
  test::checkVec2(quad->vertices[1].uv, { 1.0f, 0.0f }, "OBJ quad UV 1");
  test::checkVec2(quad->vertices[2].uv, { 1.0f, 1.0f }, "OBJ quad UV 2");
  test::checkVec2(quad->vertices[3].uv, { 0.0f, 0.0f }, "OBJ quad UV 3");
  test::checkVec2(quad->vertices[4].uv, { 1.0f, 1.0f }, "OBJ quad UV 4");
  test::checkVec2(quad->vertices[5].uv, { 0.0f, 1.0f }, "OBJ quad UV 5");
  bool quadNormalsUp = true;
  for (const Vertex& vertex : quad->vertices) {
    if (std::fabs(vertex.normal.x) > 1e-6f
        || std::fabs(vertex.normal.y) > 1e-6f
        || std::fabs(vertex.normal.z - 1.0f) > 1e-6f) {
      quadNormalsUp = false;
      break;
    }
  }
  test::check(quadNormalsUp, "OBJ loader uses the supplied vn normals");

  const std::shared_ptr<const Mesh> negative = loadObjMesh(assetDir + "negative.obj");
  test::check(negative->vertices.size() == 3, "OBJ negative indices: 3 vertices");
  test::check(negative->indices == std::vector<unsigned int>{ 0, 1, 2 },
    "OBJ negative indices resolve relative to the current vertex list");
  test::checkVec3(negative->vertices[2].position, { 0.0f, 1.0f, 0.0f },
    "OBJ negative indices map to the right vertices");
  test::checkVec2(negative->vertices[0].uv, { 0.0f, 0.0f },
    "OBJ without vt defaults UVs to zero");
  bool negativeNormalsUp = true;
  for (const Vertex& vertex : negative->vertices) {
    if (std::fabs(vertex.normal.z - 1.0f) > 1e-4f) {
      negativeNormalsUp = false;
      break;
    }
  }
  test::check(negativeNormalsUp, "OBJ loader computes a flat +Z face normal without vn");

  bool badIndexThrew = false;
  try {
    loadObjMesh(assetDir + "bad_index.obj");
  } catch (const exc::scene::MeshLoadError& error) {
    badIndexThrew = true;
    const std::string message = error.what();
    test::check(error.getCode() == exc::base::MESH_LOAD_ERROR,
      "bad OBJ index error code");
    test::check(message.find("line 5") != std::string::npos,
      "bad OBJ index error names the line");
    test::check(message.find("bad_index.obj") != std::string::npos,
      "bad OBJ index error names the file");
  }
  test::check(badIndexThrew, "OBJ out-of-range index throws MeshLoadError");

  const std::shared_ptr<const Mesh> texturedNegative =
    loadObjMesh(assetDir + "textured_negative.obj");
  test::check(texturedNegative->indices == std::vector<unsigned int>{ 0, 1, 2 },
    "OBJ relative vt indices: indices");
  test::checkVec2(texturedNegative->vertices[0].uv, { 0.0f, 0.0f },
    "OBJ relative vt: UV 0");
  test::checkVec2(texturedNegative->vertices[1].uv, { 1.0f, 0.0f },
    "OBJ relative vt: UV 1");
  test::checkVec2(texturedNegative->vertices[2].uv, { 0.0f, 1.0f },
    "OBJ relative vt: UV 2");
  bool texturedNegativeNormalsUp = true;
  for (const Vertex& vertex : texturedNegative->vertices) {
    if (std::fabs(vertex.normal.z - 1.0f) > 1e-4f) {
      texturedNegativeNormalsUp = false;
      break;
    }
  }
  test::check(texturedNegativeNormalsUp,
    "OBJ v/vt corners without vn use the computed face normal");

  const std::shared_ptr<const Mesh> mixedCorners =
    loadObjMesh(assetDir + "mixed_corners.obj");
  test::check(mixedCorners->vertices.size() == 3, "OBJ mixed corners: 3 vertices");
  test::checkVec2(mixedCorners->vertices[0].uv, { 0.0f, 0.0f },
    "OBJ mixed corners: v/vt/vn UV");
  test::checkVec2(mixedCorners->vertices[1].uv, { 0.0f, 0.0f },
    "OBJ mixed corners: v//vn has no UV");
  test::checkVec2(mixedCorners->vertices[2].uv, { 0.0f, 1.0f },
    "OBJ mixed corners: v/vt UV");

  bool badUvThrew = false;
  try {
    loadObjMesh(assetDir + "bad_uv.obj");
  } catch (const exc::scene::MeshLoadError& error) {
    badUvThrew = true;
    const std::string message = error.what();
    test::check(message.find("line 6") != std::string::npos,
      "bad OBJ texture coordinate error names the line");
    test::check(message.find("texture coordinate") != std::string::npos,
      "bad OBJ texture coordinate error says what is out of range");
  }
  test::check(badUvThrew, "OBJ out-of-range vt index throws MeshLoadError");

  test::expectError<exc::scene::MeshLoadError>(
    [&] { loadObjMesh(assetDir + "empty.obj"); }, "OBJ without faces throws");
  test::expectError<exc::scene::MeshLoadError>(
    [&] { loadObjMesh(assetDir + "missing.obj"); }, "missing OBJ throws");
  test::expectError<exc::scene::MeshLoadError>(
    [&] { loadObjMesh(assetDir + "bad_index.obj"); }, "OBJ error is a MeshLoadError");

  const std::shared_ptr<const Mesh> asciiStl = loadStlMesh(assetDir + "triangle_ascii.stl");
  test::check(asciiStl->drawMode == DrawMode::Triangles, "STL loader returns triangle geometry");
  test::check(asciiStl->vertices.size() == 3, "ASCII STL: 3 vertices");
  test::check(asciiStl->indices == std::vector<unsigned int>{ 0, 1, 2 },
    "ASCII STL: sequential indices");
  test::checkVec3(asciiStl->vertices[0].position, { 0.0f, 0.0f, 0.0f }, "ASCII STL vertex 0");
  test::checkVec3(asciiStl->vertices[1].position, { 1.0f, 0.0f, 0.0f }, "ASCII STL vertex 1");
  test::checkVec3(asciiStl->vertices[2].position, { 0.0f, 1.0f, 0.0f }, "ASCII STL vertex 2");
  test::checkVec3(asciiStl->vertices[0].normal, { 0.0f, 0.0f, 1.0f },
    "ASCII STL computes the normal from winding");
  test::checkVec2(asciiStl->vertices[0].uv, { 0.0f, 0.0f }, "STL vertices default UVs to zero");

  const std::shared_ptr<const Mesh> binaryStl = loadStlMesh(assetDir + "triangle_binary.stl");
  test::check(binaryStl->vertices.size() == 3, "binary STL: 3 vertices");
  test::check(binaryStl->indices == std::vector<unsigned int>{ 0, 1, 2 },
    "binary STL: sequential indices");
  test::checkVec3(binaryStl->vertices[0].position, { 0.0f, 0.0f, 0.0f },
    "binary STL vertex 0");
  test::checkVec3(binaryStl->vertices[1].position, { 1.0f, 0.0f, 0.0f },
    "binary STL vertex 1");
  test::checkVec3(binaryStl->vertices[2].position, { 0.0f, 1.0f, 0.0f },
    "binary STL vertex 2");
  test::checkVec3(binaryStl->vertices[0].normal, { 0.0f, 0.0f, 1.0f },
    "binary STL computes the normal from winding");
  test::checkVec2(binaryStl->vertices[0].uv, { 0.0f, 0.0f },
    "binary STL vertices default UVs to zero");
  test::check(binaryStl->vertices[0].normal.z > 0.999f,
    "binary STL is detected by size even with a solid-like header");

  test::expectError<exc::scene::MeshLoadError>(
    [&] { loadStlMesh(assetDir + "bad.stl"); }, "invalid STL throws MeshLoadError");
  test::expectError<exc::scene::MeshLoadError>(
    [&] { loadStlMesh(assetDir + "missing.stl"); }, "missing STL throws MeshLoadError");

  return test::finish("loaders");
}
