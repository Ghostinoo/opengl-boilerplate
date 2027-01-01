#include <cmath>
#include <string>
#include <vector>

#include "testSupport.hpp"

#include <gh/exceptions.hpp>
#include <gh/scene.hpp>

namespace
{

void validateTriangleMesh(const Mesh& mesh, const std::string& label)
{
  test::check(mesh.drawMode == DrawMode::Triangles, (label + ": triangle draw mode").c_str());
  test::check(!mesh.vertices.empty(), (label + ": has vertices").c_str());
  test::check(!mesh.indices.empty(), (label + ": has indices").c_str());
  test::check(mesh.indices.size() % 3 == 0, (label + ": index count is a multiple of 3").c_str());

  bool indicesInRange = true;
  for (unsigned int index : mesh.indices) {
    if (index >= mesh.vertices.size()) {
      indicesInRange = false;
      break;
    }
  }
  test::check(indicesInRange, (label + ": indices are in range").c_str());

  bool normalsUnit = true;
  for (const Vertex& vertex : mesh.vertices) {
    if (std::fabs(length(vertex.normal) - 1.0f) > 1e-4f) {
      normalsUnit = false;
      break;
    }
  }
  test::check(normalsUnit, (label + ": normals are unit length").c_str());

  bool windingMatchesNormals = true;
  for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
    const Vertex& a = mesh.vertices[mesh.indices[i]];
    const Vertex& b = mesh.vertices[mesh.indices[i + 1]];
    const Vertex& c = mesh.vertices[mesh.indices[i + 2]];
    const Vec3 geometric = cross(b.position - a.position, c.position - a.position);
    if (length(geometric) <= 1e-6f) {
      continue;
    }
    const Vec3 averageNormal = normalize(a.normal + b.normal + c.normal);
    if (dot(normalize(geometric), averageNormal) <= 0.0f) {
      windingMatchesNormals = false;
      break;
    }
  }
  test::check(windingMatchesNormals, (label + ": winding matches normals").c_str());
}

void checkBounds(
  const Mesh& mesh,
  const Vec3& expectedMin,
  const Vec3& expectedMax,
  const char* label
)
{
  Vec3 minimum = mesh.vertices.front().position;
  Vec3 maximum = minimum;
  for (const Vertex& vertex : mesh.vertices) {
    minimum.x = std::fmin(minimum.x, vertex.position.x);
    minimum.y = std::fmin(minimum.y, vertex.position.y);
    minimum.z = std::fmin(minimum.z, vertex.position.z);
    maximum.x = std::fmax(maximum.x, vertex.position.x);
    maximum.y = std::fmax(maximum.y, vertex.position.y);
    maximum.z = std::fmax(maximum.z, vertex.position.z);
  }
  test::checkVec3(minimum, expectedMin, label);
  test::checkVec3(maximum, expectedMax, label);
}

void checkUVInUnitRange(const Mesh& mesh, const char* label)
{
  bool inRange = true;
  for (const Vertex& vertex : mesh.vertices) {
    if (vertex.uv.x < -1e-6f || vertex.uv.x > 1.0f + 1e-6f
        || vertex.uv.y < -1e-6f || vertex.uv.y > 1.0f + 1e-6f) {
      inRange = false;
      break;
    }
  }
  test::check(inRange, label);
}

} // namespace

int main()
{
  const std::shared_ptr<const Mesh> box = makeBoxMesh({ 2.0f, 1.0f, 3.0f });
  test::check(box->vertices.size() == 24, "box: 24 vertices");
  test::check(box->indices.size() == 36, "box: 36 indices");
  checkBounds(*box, { -1.0f, -0.5f, -1.5f }, { 1.0f, 0.5f, 1.5f }, "box bounds");
  checkUVInUnitRange(*box, "box UVs lie in [0, 1]");
  validateTriangleMesh(*box, "box");

  const std::shared_ptr<const Mesh> plane = makePlaneMesh({ 4.0f, 2.0f });
  test::check(plane->vertices.size() == 4, "plane: 4 vertices");
  test::check(plane->indices.size() == 6, "plane: 6 indices");
  checkBounds(*plane, { -2.0f, -1.0f, 0.0f }, { 2.0f, 1.0f, 0.0f }, "plane bounds");
  test::checkVec2(plane->vertices[0].uv, { 0.0f, 0.0f }, "plane UV 0");
  test::checkVec2(plane->vertices[1].uv, { 1.0f, 0.0f }, "plane UV 1");
  test::checkVec2(plane->vertices[2].uv, { 1.0f, 1.0f }, "plane UV 2");
  test::checkVec2(plane->vertices[3].uv, { 0.0f, 1.0f }, "plane UV 3");
  bool planeNormalsUp = true;
  for (const Vertex& vertex : plane->vertices) {
    if (std::fabs(vertex.normal.x) > 1e-6f
        || std::fabs(vertex.normal.y) > 1e-6f
        || std::fabs(vertex.normal.z - 1.0f) > 1e-6f) {
      planeNormalsUp = false;
      break;
    }
  }
  test::check(planeNormalsUp, "plane normals point along +Z");
  validateTriangleMesh(*plane, "plane");

  const std::shared_ptr<const Mesh> sphere = makeSphereMesh(2.0f, 8);
  test::check(sphere->vertices.size() == 45, "sphere: 45 vertices");
  test::check(sphere->indices.size() == 192, "sphere: 192 indices");
  checkBounds(*sphere, { -2.0f, -2.0f, -2.0f }, { 2.0f, 2.0f, 2.0f }, "sphere bounds");
  bool sphereOnRadius = true;
  for (const Vertex& vertex : sphere->vertices) {
    if (std::fabs(length(vertex.position) - 2.0f) > 1e-4f) {
      sphereOnRadius = false;
      break;
    }
  }
  test::check(sphereOnRadius, "sphere vertices lie on the radius");
  checkUVInUnitRange(*sphere, "sphere UVs lie in [0, 1]");
  test::checkVec2(sphere->vertices[0].uv, { 0.0f, 1.0f }, "sphere pole UV at u=0, v=1");
  test::checkVec2(sphere->vertices[8].uv, { 1.0f, 1.0f }, "sphere pole UV at u=1, v=1");
  test::checkVec2(sphere->vertices[36].uv, { 0.0f, 0.0f }, "sphere south pole UV at u=0, v=0");
  test::checkVec2(sphere->vertices[44].uv, { 1.0f, 0.0f }, "sphere south pole UV at u=1, v=0");
  validateTriangleMesh(*sphere, "sphere");

  const std::shared_ptr<const Mesh> cylinder = makeCylinderMesh(1.0f, 2.0f, 6);
  test::check(cylinder->vertices.size() == 26, "cylinder: 26 vertices");
  test::check(cylinder->indices.size() == 72, "cylinder: 72 indices");
  checkBounds(*cylinder, { -1.0f, -0.8660254f, -1.0f }, { 1.0f, 0.8660254f, 1.0f },
    "cylinder bounds");
  test::checkVec2(cylinder->vertices[0].uv, { 0.0f, 0.0f }, "cylinder side bottom UV");
  test::checkVec2(cylinder->vertices[1].uv, { 0.0f, 1.0f }, "cylinder side top UV");
  test::checkVec2(cylinder->vertices[2].uv, { 1.0f / 6.0f, 0.0f },
    "cylinder side next segment UV");
  test::checkVec2(cylinder->vertices[12].uv, { 0.5f, 0.5f }, "cylinder top cap center UV");
  test::checkVec2(cylinder->vertices[13].uv, { 1.0f, 0.5f }, "cylinder top cap ring UV");
  test::checkVec2(cylinder->vertices[19].uv, { 0.5f, 0.5f },
    "cylinder bottom cap center UV");
  test::checkVec2(cylinder->vertices[20].uv, { 1.0f, 0.5f },
    "cylinder bottom cap ring UV");
  checkUVInUnitRange(*cylinder, "cylinder UVs lie in [0, 1]");
  validateTriangleMesh(*cylinder, "cylinder");

  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makeBoxMesh({ 0.0f, 1.0f, 1.0f }); }, "box rejects zero X size");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makeBoxMesh({ 1.0f, -1.0f, 1.0f }); }, "box rejects negative Y size");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makePlaneMesh({ 0.0f, 1.0f, 1.0f }); }, "plane rejects zero X size");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makePlaneMesh({ 1.0f, 0.0f, 1.0f }); }, "plane rejects zero Y size");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makeSphereMesh(0.0f, 8); }, "sphere rejects zero radius");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makeSphereMesh(1.0f, 2); }, "sphere rejects fewer than 3 segments");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makeCylinderMesh(0.0f, 1.0f, 8); }, "cylinder rejects zero radius");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makeCylinderMesh(1.0f, 0.0f, 8); }, "cylinder rejects zero height");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makeCylinderMesh(1.0f, 1.0f, 2); }, "cylinder rejects fewer than 3 segments");

  const std::vector<Vec3> linePoints = {
    { 0.0f, 0.0f, 0.0f },
    { 1.0f, 0.0f, 0.0f },
    { 1.0f, 1.0f, 0.0f }
  };
  const std::shared_ptr<const Mesh> openLine = makeLineMesh(linePoints);
  test::check(openLine->drawMode == DrawMode::LineStrip, "open line uses LineStrip");
  test::check(openLine->vertices.size() == 3, "open line: 3 vertices");
  test::check(openLine->indices == std::vector<unsigned int>{ 0, 1, 2 },
    "open line: sequential indices");
  test::checkVec3(openLine->vertices[1].position, { 1.0f, 0.0f, 0.0f },
    "open line keeps point positions");
  test::checkVec3(openLine->vertices[0].normal, { 0.0f, 0.0f, 1.0f },
    "line vertices carry the default normal");
  test::checkVec2(openLine->vertices[0].uv, { 0.0f, 0.0f }, "line vertices default UVs to zero");

  const std::shared_ptr<const Mesh> closedLine = makeLineMesh(linePoints, true);
  test::check(closedLine->drawMode == DrawMode::LineLoop, "closed line uses LineLoop");
  test::check(closedLine->indices.size() == 3, "closed line: 3 indices");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makeLineMesh({ { 0.0f, 0.0f, 0.0f } }); }, "line rejects fewer than 2 points");

  const std::shared_ptr<const Mesh> segments = makeLineSegmentsMesh({
    { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }
  });
  test::check(segments->drawMode == DrawMode::Lines, "line segments use Lines");
  test::check(segments->indices == std::vector<unsigned int>{ 0, 1, 2, 3 },
    "line segments: sequential indices");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makeLineSegmentsMesh({ { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f },
      { 0.0f, 1.0f, 0.0f } }); }, "line segments reject an odd point count");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makeLineSegmentsMesh({ { 0.0f, 0.0f, 0.0f } }); },
    "line segments reject fewer than 2 points");

  const std::shared_ptr<const Mesh> cloud = makePointCloudMesh(linePoints);
  test::check(cloud->drawMode == DrawMode::Points, "point cloud uses Points");
  test::check(cloud->indices.size() == 3, "point cloud: 3 indices");
  test::checkVec2(cloud->vertices[0].uv, { 0.0f, 0.0f },
    "point cloud vertices default UVs to zero");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [] { makePointCloudMesh({}); }, "point cloud rejects no points");

  const std::vector<Vertex> vertices = {
    { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
    { { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
    { { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } }
  };
  DynamicMesh triangles(vertices, { 0, 1, 2 });
  test::check(triangles.getDrawMode() == DrawMode::Triangles, "dynamic mesh defaults to Triangles");
  test::check(triangles.getRevision() == 0, "dynamic mesh starts at revision 0");
  test::check(triangles.getVertices().size() == 3, "dynamic mesh stores vertices");
  triangles.setVertices(vertices);
  test::check(triangles.getRevision() == 1, "setVertices bumps revision");
  triangles.setIndices({ 2, 1, 0 });
  test::check(triangles.getRevision() == 2, "setIndices bumps revision");
  test::check(triangles.getIndices().front() == 2, "setIndices replaces indices");
  triangles.setGeometry(vertices, { 0, 1, 2 });
  test::check(triangles.getRevision() == 3, "setGeometry bumps revision once");
  test::check(triangles.getIndices().front() == 0, "setGeometry replaces indices");

  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { triangles.setIndices({ 0, 1 }); }, "dynamic triangles reject two indices");
  test::check(triangles.getRevision() == 3, "failed setIndices keeps revision");
  test::check(triangles.getIndices() == std::vector<unsigned int>{ 0, 1, 2 },
    "failed setIndices keeps previous indices");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { triangles.setIndices({ 0, 1, 5 }); }, "dynamic mesh rejects out-of-range indices");
  test::check(triangles.getIndices() == std::vector<unsigned int>{ 0, 1, 2 },
    "out-of-range setIndices keeps previous indices");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { triangles.setVertices({}); }, "dynamic mesh rejects empty vertices");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { triangles.setIndices({}); }, "dynamic mesh rejects empty indices");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { DynamicMesh bad(vertices, { 0, 1 }); }, "dynamic triangle constructor validates count");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { DynamicMesh bad({}, { 0 }); }, "dynamic constructor rejects empty vertices");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { DynamicMesh bad(vertices, {}); }, "dynamic constructor rejects empty indices");

  DynamicMesh lineList(vertices, { 0, 1 }, DrawMode::Lines);
  test::check(lineList.getDrawMode() == DrawMode::Lines, "dynamic Lines mode");
  test::check(lineList.getRevision() == 0, "dynamic Lines starts at revision 0");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { lineList.setIndices({ 0, 1, 2 }); }, "dynamic Lines reject odd index count");
  test::check(lineList.getIndices().size() == 2, "failed Lines setIndices keeps indices");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { DynamicMesh bad(vertices, { 0, 1, 2 }, DrawMode::Lines); },
    "dynamic Lines constructor validates even index count");

  DynamicMesh strip(vertices, { 0, 1, 2 }, DrawMode::LineStrip);
  test::check(strip.getDrawMode() == DrawMode::LineStrip, "dynamic LineStrip mode");
  DynamicMesh points(vertices, { 0, 1, 2 }, DrawMode::Points);
  test::check(points.getDrawMode() == DrawMode::Points, "dynamic Points mode");
  points.setIndices({ 0, 2 });
  test::check(points.getRevision() == 1, "dynamic Points accepts any non-empty index list");

  return test::finish("geometry");
}
