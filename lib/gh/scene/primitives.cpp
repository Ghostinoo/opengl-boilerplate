#include <gh/scene.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include <gh/exceptions.hpp>

namespace
{

constexpr float PI = 3.14159265358979323846f;

static_assert(sizeof(Vertex) == 8 * sizeof(float), "Vertex must be tightly packed");
static_assert(offsetof(Vertex, normal) == 3 * sizeof(float), "Vertex normal offset");
static_assert(offsetof(Vertex, uv) == 6 * sizeof(float), "Vertex uv offset");

void addTriangle(Mesh& mesh, unsigned int a, unsigned int b, unsigned int c)
{
  mesh.indices.push_back(a);
  mesh.indices.push_back(b);
  mesh.indices.push_back(c);
}

void addQuad(
  Mesh& mesh,
  const Vec3& a,
  const Vec3& b,
  const Vec3& c,
  const Vec3& d,
  const Vec3& normal
)
{
  const unsigned int base = static_cast<unsigned int>(mesh.vertices.size());
  mesh.vertices.push_back({ a, normal, { 0.0f, 0.0f } });
  mesh.vertices.push_back({ b, normal, { 1.0f, 0.0f } });
  mesh.vertices.push_back({ c, normal, { 1.0f, 1.0f } });
  mesh.vertices.push_back({ d, normal, { 0.0f, 1.0f } });
  addTriangle(mesh, base, base + 1, base + 2);
  addTriangle(mesh, base, base + 2, base + 3);
}

} // namespace

std::shared_ptr<const Mesh> makeBoxMesh(const Vec3& size)
{
  if (!(size.x > 0.0f && size.y > 0.0f && size.z > 0.0f)) {
    throw exc::scene::InvalidSceneArgumentError("Box size must have positive components");
  }

  const float hx = size.x * 0.5f;
  const float hy = size.y * 0.5f;
  const float hz = size.z * 0.5f;
  Mesh mesh;

  addQuad(mesh, { hx, -hy, -hz }, { hx, hy, -hz }, { hx, hy, hz }, { hx, -hy, hz },
    { 1.0f, 0.0f, 0.0f });
  addQuad(mesh, { -hx, hy, -hz }, { -hx, -hy, -hz }, { -hx, -hy, hz }, { -hx, hy, hz },
    { -1.0f, 0.0f, 0.0f });
  addQuad(mesh, { hx, hy, -hz }, { -hx, hy, -hz }, { -hx, hy, hz }, { hx, hy, hz },
    { 0.0f, 1.0f, 0.0f });
  addQuad(mesh, { -hx, -hy, -hz }, { hx, -hy, -hz }, { hx, -hy, hz }, { -hx, -hy, hz },
    { 0.0f, -1.0f, 0.0f });
  addQuad(mesh, { -hx, -hy, hz }, { hx, -hy, hz }, { hx, hy, hz }, { -hx, hy, hz },
    { 0.0f, 0.0f, 1.0f });
  addQuad(mesh, { -hx, hy, -hz }, { hx, hy, -hz }, { hx, -hy, -hz }, { -hx, -hy, -hz },
    { 0.0f, 0.0f, -1.0f });

  return std::make_shared<Mesh>(std::move(mesh));
}

std::shared_ptr<const Mesh> makePlaneMesh(const Vec3& size)
{
  if (!(size.x > 0.0f && size.y > 0.0f)) {
    throw exc::scene::InvalidSceneArgumentError("Plane size must have positive X and Y");
  }

  const float hx = size.x * 0.5f;
  const float hy = size.y * 0.5f;
  Mesh mesh;
  addQuad(mesh, { -hx, -hy, 0.0f }, { hx, -hy, 0.0f }, { hx, hy, 0.0f }, { -hx, hy, 0.0f },
    { 0.0f, 0.0f, 1.0f });
  return std::make_shared<Mesh>(std::move(mesh));
}

std::shared_ptr<const Mesh> makeSphereMesh(float radius, int segments)
{
  if (!(radius > 0.0f)) {
    throw exc::scene::InvalidSceneArgumentError("Sphere radius must be positive");
  }
  if (segments < 3) {
    throw exc::scene::InvalidSceneArgumentError("Sphere needs at least 3 segments");
  }

  const int stacks = std::max(2, segments / 2);
  const int stride = segments + 1;
  Mesh mesh;
  mesh.vertices.reserve(static_cast<std::size_t>((stacks + 1) * stride));

  for (int stack = 0; stack <= stacks; ++stack) {
    const float phi = PI * static_cast<float>(stack) / static_cast<float>(stacks);
    const float z = std::cos(phi) * radius;
    const float ringRadius = std::sin(phi) * radius;
    for (int segment = 0; segment <= segments; ++segment) {
      const float theta =
        2.0f * PI * static_cast<float>(segment) / static_cast<float>(segments);
      const Vec3 position{
        std::cos(theta) * ringRadius,
        std::sin(theta) * ringRadius,
        z
      };
      const float u = static_cast<float>(segment) / static_cast<float>(segments);
      const float v =
        1.0f - static_cast<float>(stack) / static_cast<float>(stacks);
      mesh.vertices.push_back({ position, normalize(position), { u, v } });
    }
  }

  for (int stack = 0; stack < stacks; ++stack) {
    for (int segment = 0; segment < segments; ++segment) {
      const unsigned int a = static_cast<unsigned int>(stack * stride + segment);
      const unsigned int b = a + static_cast<unsigned int>(stride);
      const unsigned int c = a + 1;
      const unsigned int d = b + 1;
      addTriangle(mesh, a, b, c);
      addTriangle(mesh, c, b, d);
    }
  }

  return std::make_shared<Mesh>(std::move(mesh));
}

std::shared_ptr<const Mesh> makeCylinderMesh(float radius, float height, int segments)
{
  if (!(radius > 0.0f)) {
    throw exc::scene::InvalidSceneArgumentError("Cylinder radius must be positive");
  }
  if (!(height > 0.0f)) {
    throw exc::scene::InvalidSceneArgumentError("Cylinder height must be positive");
  }
  if (segments < 3) {
    throw exc::scene::InvalidSceneArgumentError("Cylinder needs at least 3 segments");
  }

  const float halfHeight = height * 0.5f;
  Mesh mesh;

  for (int segment = 0; segment < segments; ++segment) {
    const float theta =
      2.0f * PI * static_cast<float>(segment) / static_cast<float>(segments);
    const float u = static_cast<float>(segment) / static_cast<float>(segments);
    const Vec3 normal{ std::cos(theta), std::sin(theta), 0.0f };
    const Vec3 bottom{ normal.x * radius, normal.y * radius, -halfHeight };
    const Vec3 top{ bottom.x, bottom.y, halfHeight };
    mesh.vertices.push_back({ bottom, normal, { u, 0.0f } });
    mesh.vertices.push_back({ top, normal, { u, 1.0f } });
  }

  for (int segment = 0; segment < segments; ++segment) {
    const unsigned int current = static_cast<unsigned int>(segment * 2);
    const unsigned int next = static_cast<unsigned int>(((segment + 1) % segments) * 2);
    addTriangle(mesh, current, next, current + 1);
    addTriangle(mesh, current + 1, next, next + 1);
  }

  const unsigned int topCenter = static_cast<unsigned int>(mesh.vertices.size());
  mesh.vertices.push_back({
    { 0.0f, 0.0f, halfHeight },
    { 0.0f, 0.0f, 1.0f },
    { 0.5f, 0.5f }
  });
  const unsigned int topRing = static_cast<unsigned int>(mesh.vertices.size());
  for (int segment = 0; segment < segments; ++segment) {
    const float theta =
      2.0f * PI * static_cast<float>(segment) / static_cast<float>(segments);
    const Vec3 position{ std::cos(theta) * radius, std::sin(theta) * radius, halfHeight };
    mesh.vertices.push_back({
      position,
      { 0.0f, 0.0f, 1.0f },
      { 0.5f + 0.5f * std::cos(theta), 0.5f + 0.5f * std::sin(theta) }
    });
  }
  for (int segment = 0; segment < segments; ++segment) {
    const unsigned int current = topRing + static_cast<unsigned int>(segment);
    const unsigned int next = topRing + static_cast<unsigned int>((segment + 1) % segments);
    addTriangle(mesh, topCenter, current, next);
  }

  const unsigned int bottomCenter = static_cast<unsigned int>(mesh.vertices.size());
  mesh.vertices.push_back({
    { 0.0f, 0.0f, -halfHeight },
    { 0.0f, 0.0f, -1.0f },
    { 0.5f, 0.5f }
  });
  const unsigned int bottomRing = static_cast<unsigned int>(mesh.vertices.size());
  for (int segment = 0; segment < segments; ++segment) {
    const float theta =
      2.0f * PI * static_cast<float>(segment) / static_cast<float>(segments);
    const Vec3 position{ std::cos(theta) * radius, std::sin(theta) * radius, -halfHeight };
    mesh.vertices.push_back({
      position,
      { 0.0f, 0.0f, -1.0f },
      { 0.5f + 0.5f * std::cos(theta), 0.5f + 0.5f * std::sin(theta) }
    });
  }
  for (int segment = 0; segment < segments; ++segment) {
    const unsigned int current = bottomRing + static_cast<unsigned int>(segment);
    const unsigned int next =
      bottomRing + static_cast<unsigned int>((segment + 1) % segments);
    addTriangle(mesh, bottomCenter, next, current);
  }

  return std::make_shared<Mesh>(std::move(mesh));
}

std::shared_ptr<const Mesh> makeLineMesh(const std::vector<Vec3>& points, bool closed)
{
  if (points.size() < 2) {
    throw exc::scene::InvalidSceneArgumentError(
      "Line needs at least 2 points"
    );
  }
  Mesh mesh;
  mesh.drawMode = closed ? DrawMode::LineLoop : DrawMode::LineStrip;
  mesh.vertices.reserve(points.size());
  mesh.indices.reserve(points.size());
  for (const Vec3& point : points) {
    mesh.vertices.push_back({ point, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f } });
  }
  for (std::size_t i = 0; i < points.size(); ++i) {
    mesh.indices.push_back(static_cast<unsigned int>(i));
  }
  return std::make_shared<Mesh>(std::move(mesh));
}

std::shared_ptr<const Mesh> makeLineSegmentsMesh(const std::vector<Vec3>& points)
{
  if (points.size() < 2 || points.size() % 2 != 0) {
    throw exc::scene::InvalidSceneArgumentError(
      "Line segments need an even number of points (pairs), at least 2"
    );
  }
  Mesh mesh;
  mesh.drawMode = DrawMode::Lines;
  mesh.vertices.reserve(points.size());
  mesh.indices.reserve(points.size());
  for (const Vec3& point : points) {
    mesh.vertices.push_back({ point, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f } });
  }
  for (std::size_t i = 0; i < points.size(); ++i) {
    mesh.indices.push_back(static_cast<unsigned int>(i));
  }
  return std::make_shared<Mesh>(std::move(mesh));
}

std::shared_ptr<const Mesh> makePointCloudMesh(const std::vector<Vec3>& points)
{
  if (points.empty()) {
    throw exc::scene::InvalidSceneArgumentError(
      "Point cloud needs at least 1 point"
    );
  }
  Mesh mesh;
  mesh.drawMode = DrawMode::Points;
  mesh.vertices.reserve(points.size());
  mesh.indices.reserve(points.size());
  for (const Vec3& point : points) {
    mesh.vertices.push_back({ point, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f } });
  }
  for (std::size_t i = 0; i < points.size(); ++i) {
    mesh.indices.push_back(static_cast<unsigned int>(i));
  }
  return std::make_shared<Mesh>(std::move(mesh));
}
