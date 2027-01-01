#include <gh/scene.hpp>

#include <utility>

Leaf::Leaf(
  std::shared_ptr<const Mesh> meshData,
  const LeafOptions& options,
  RigidNode* parentNode
)
  : parent(parentNode),
    mesh(std::move(meshData)),
    color(options.color),
    localPosition(options.position),
    localRotation(options.rotation),
    texture(options.texture),
    uvScale(options.uvScale),
    uvOffset(options.uvOffset)
{
}

Leaf::Leaf(
  std::shared_ptr<DynamicMesh> dynamicMeshData,
  const LeafOptions& options,
  RigidNode* parentNode
)
  : parent(parentNode),
    dynamicMesh(std::move(dynamicMeshData)),
    color(options.color),
    localPosition(options.position),
    localRotation(options.rotation),
    texture(options.texture),
    uvScale(options.uvScale),
    uvOffset(options.uvOffset)
{
}

void Leaf::setColor(const Vec4& newColor)
{
  color = newColor;
}

void Leaf::setPosition(const Vec3& newPosition)
{
  localPosition = newPosition;
}

void Leaf::setRotation(const Quat& newRotation)
{
  localRotation = normalize(newRotation);
}

void Leaf::setRotation(const Vec3& eulerRadians)
{
  localRotation = Quat::fromEuler(eulerRadians);
}

void Leaf::setRotation(const Mat4& rotationMatrix)
{
  localRotation = Quat::fromRotationMatrix(rotationMatrix);
}

const Vec4& Leaf::getColor() const
{
  return color;
}

const std::shared_ptr<const Mesh>& Leaf::getMesh() const
{
  return mesh;
}

const std::shared_ptr<DynamicMesh>& Leaf::getDynamicMesh() const
{
  return dynamicMesh;
}

const std::shared_ptr<const Texture>& Leaf::getTexture() const
{
  return texture;
}

const Vec2& Leaf::getUVScale() const
{
  return uvScale;
}

const Vec2& Leaf::getUVOffset() const
{
  return uvOffset;
}

Mat4 Leaf::getWorldMatrix() const
{
  const Mat4 local = Mat4::translation(localPosition) * Mat4::rotation(localRotation);
  if (parent != nullptr) {
    return parent->getWorldMatrix() * local;
  }
  return local;
}
