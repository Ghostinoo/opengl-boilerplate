#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <gh/math.hpp>

namespace managers
{
class Window;
}

class Texture;

enum class DrawMode
{
  Triangles,
  Lines,
  LineStrip,
  LineLoop,
  Points
};

struct Vertex
{
  Vec3 position;
  Vec3 normal;
  Vec2 uv{};
};

struct Mesh
{
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;
  DrawMode drawMode = DrawMode::Triangles;
};

std::shared_ptr<const Mesh> makeBoxMesh(const Vec3& size);
std::shared_ptr<const Mesh> makeSphereMesh(float radius, int segments = 32);
std::shared_ptr<const Mesh> makeCylinderMesh(float radius, float height, int segments = 32);
std::shared_ptr<const Mesh> makePlaneMesh(const Vec3& size);
std::shared_ptr<const Mesh> makeLineMesh(const std::vector<Vec3>& points, bool closed = false);
std::shared_ptr<const Mesh> makeLineSegmentsMesh(const std::vector<Vec3>& points);
std::shared_ptr<const Mesh> makePointCloudMesh(const std::vector<Vec3>& points);

std::shared_ptr<const Mesh> loadObjMesh(const std::string& path);
std::shared_ptr<const Mesh> loadStlMesh(const std::string& path);

class DynamicMesh
{
private:
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;
  DrawMode drawMode = DrawMode::Triangles;
  std::uint64_t revision = 0;

public:
  DynamicMesh(
    std::vector<Vertex> newVertices,
    std::vector<unsigned int> newIndices,
    DrawMode newDrawMode = DrawMode::Triangles
  );

  void setVertices(std::vector<Vertex> newVertices);
  void setIndices(std::vector<unsigned int> newIndices);
  void setGeometry(
    std::vector<Vertex> newVertices,
    std::vector<unsigned int> newIndices
  );

  const std::vector<Vertex>& getVertices() const;
  const std::vector<unsigned int>& getIndices() const;
  DrawMode getDrawMode() const;
  std::uint64_t getRevision() const;
};

enum class Primitive
{
  Box,
  Sphere,
  Cylinder,
  Plane
};

struct LeafOptions
{
  Vec4 color = { 0.8f, 0.8f, 0.8f, 1.0f };
  Vec3 position = { 0.0f, 0.0f, 0.0f };
  Quat rotation{};
  std::shared_ptr<const Texture> texture{};
  Vec2 uvScale = { 1.0f, 1.0f };
  Vec2 uvOffset = { 0.0f, 0.0f };
};

struct PrimitiveOptions
{
  Vec4 color = { 0.8f, 0.8f, 0.8f, 1.0f };
  Vec3 position = { 0.0f, 0.0f, 0.0f };
  Quat rotation{};
  float radius = 0.5f;
  float height = 1.0f;
  Vec3 size = { 1.0f, 1.0f, 1.0f };
  int segments = 32;
  std::shared_ptr<const Texture> texture{};
  Vec2 uvScale = { 1.0f, 1.0f };
  Vec2 uvOffset = { 0.0f, 0.0f };
};

class RigidNode;

class Leaf
{
private:
  RigidNode* parent = nullptr;
  std::shared_ptr<const Mesh> mesh;
  std::shared_ptr<DynamicMesh> dynamicMesh;
  Vec4 color = { 0.8f, 0.8f, 0.8f, 1.0f };
  Vec3 localPosition{};
  Quat localRotation{};
  std::shared_ptr<const Texture> texture;
  Vec2 uvScale = { 1.0f, 1.0f };
  Vec2 uvOffset = { 0.0f, 0.0f };

  Leaf(
    std::shared_ptr<const Mesh> meshData,
    const LeafOptions& options,
    RigidNode* parentNode
  );
  Leaf(
    std::shared_ptr<DynamicMesh> dynamicMeshData,
    const LeafOptions& options,
    RigidNode* parentNode
  );
  friend class RigidNode;

public:
  Leaf(const Leaf&) = delete;
  Leaf& operator=(const Leaf&) = delete;
  Leaf(Leaf&&) = delete;
  Leaf& operator=(Leaf&&) = delete;

  void setColor(const Vec4& newColor);
  void setPosition(const Vec3& newPosition);
  void setRotation(const Quat& newRotation);
  void setRotation(const Vec3& eulerRadians);
  void setRotation(const Mat4& rotationMatrix);

  const Vec4& getColor() const;
  const std::shared_ptr<const Mesh>& getMesh() const;
  const std::shared_ptr<DynamicMesh>& getDynamicMesh() const;
  const std::shared_ptr<const Texture>& getTexture() const;
  const Vec2& getUVScale() const;
  const Vec2& getUVOffset() const;
  Mat4 getWorldMatrix() const;
};

class RigidNode
{
private:
  RigidNode* parent = nullptr;
  Vec3 localPosition{};
  Quat localRotation{};
  std::vector<std::unique_ptr<RigidNode>> children;
  std::vector<std::unique_ptr<Leaf>> leaves;

  explicit RigidNode(RigidNode* parentNode);
  friend class Scene;

public:
  RigidNode(const RigidNode&) = delete;
  RigidNode& operator=(const RigidNode&) = delete;
  RigidNode(RigidNode&&) = delete;
  RigidNode& operator=(RigidNode&&) = delete;
  ~RigidNode() noexcept;

  RigidNode& addRigid();
  Leaf& add(Primitive primitive, const PrimitiveOptions& options);
  Leaf& add(std::shared_ptr<const Mesh> meshData, const LeafOptions& options);
  Leaf& add(std::shared_ptr<DynamicMesh> dynamicMeshData, const LeafOptions& options);

  void setPosition(const Vec3& newPosition);
  void setRotation(const Quat& newRotation);
  void setRotation(const Vec3& eulerRadians);
  void setRotation(const Mat4& rotationMatrix);

  Mat4 getWorldMatrix() const;
  const std::vector<std::unique_ptr<RigidNode>>& getChildren() const;
  const std::vector<std::unique_ptr<Leaf>>& getLeaves() const;
};

class Camera
{
private:
  Vec3 position{};
  Quat rotation{};
  Mat4 view{};
  Mat4 projection{};
  float fovY = 1.04719755f;
  float aspect = 4.0f / 3.0f;
  float nearPlane = 0.1f;
  float farPlane = 100.0f;

  void updateProjection();
  void updateView();

public:
  Camera();

  void setPerspective(
    float newFovY,
    float newAspect,
    float newNearPlane,
    float newFarPlane
  );
  void setAspect(float newAspect);
  void lookAt(
    const Vec3& eye,
    const Vec3& target,
    const Vec3& up = { 0.0f, 0.0f, 1.0f }
  );
  void setView(const Mat4& newView);
  void setPosition(const Vec3& newPosition);
  void setRotation(const Quat& newRotation);
  void setRotation(const Vec3& eulerRadians);
  void setRotation(const Mat4& rotationMatrix);

  const Vec3& getPosition() const;
  const Quat& getRotation() const;
  const Mat4& getView() const;
  const Mat4& getProjection() const;
  Mat4 getViewProjection() const;
};

class FreeCameraController
{
private:
  float yaw = 0.0f;
  float pitch = 0.0f;
  float moveSpeed = 3.0f;
  float mouseSensitivity = 0.0025f;

public:
  void update(Camera& camera, managers::Window& window, float dt);

  void setMoveSpeed(float newMoveSpeed);
  void setMouseSensitivity(float newMouseSensitivity);
  void setYawPitch(float newYaw, float newPitch);
};

class FollowCameraController
{
private:
  const RigidNode* target = nullptr;
  float distance = 5.0f;
  float yaw = 0.78539816f;
  float pitch = 0.52359878f;
  float mouseSensitivity = 0.005f;
  float zoomFactor = 0.9f;
  float minDistance = 0.1f;
  float maxDistance = 1000.0f;

public:
  explicit FollowCameraController(const RigidNode& targetNode, float initialDistance = 5.0f);

  void update(Camera& camera, managers::Window& window);

  void setDistance(float newDistance);
  void setYawPitch(float newYaw, float newPitch);
  void setMouseSensitivity(float newSensitivity);
};

class Scene
{
private:
  class Renderer;

  std::vector<std::unique_ptr<RigidNode>> roots;
  std::unique_ptr<Renderer> renderer;
  Vec4 backgroundColor = { 0.10f, 0.12f, 0.15f, 1.0f };
  Vec3 sunDirection = { 0.4f, -0.6f, 0.8f };
  Vec3 sunColor = { 1.0f, 1.0f, 1.0f };
  Vec3 ambient = { 0.2f, 0.2f, 0.2f };

public:
  Scene();
  ~Scene() noexcept;
  Scene(const Scene&) = delete;
  Scene& operator=(const Scene&) = delete;
  Scene(Scene&& other) noexcept;
  Scene& operator=(Scene&& other) noexcept;

  RigidNode& rigid();
  void draw(const Camera& camera);

  void setBackgroundColor(const Vec4& newColor);
  void setSunDirection(const Vec3& direction);
  void setSunColor(const Vec3& newColor);
  void setAmbient(const Vec3& newAmbient);
};
