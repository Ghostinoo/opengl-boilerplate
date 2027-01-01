#include <gh/scene.hpp>

#include <memory>
#include <utility>

#include <gh/exceptions.hpp>

namespace
{

LeafOptions leafOptionsFrom(const PrimitiveOptions& options)
{
  LeafOptions result;
  result.color = options.color;
  result.position = options.position;
  result.rotation = options.rotation;
  result.texture = options.texture;
  result.uvScale = options.uvScale;
  result.uvOffset = options.uvOffset;
  return result;
}

} // namespace

RigidNode::RigidNode(RigidNode* parentNode)
  : parent(parentNode)
{
}

RigidNode::~RigidNode() noexcept = default;

RigidNode& RigidNode::addRigid()
{
  children.push_back(std::unique_ptr<RigidNode>(new RigidNode(this)));
  return *children.back();
}

Leaf& RigidNode::add(Primitive primitive, const PrimitiveOptions& options)
{
  std::shared_ptr<const Mesh> meshData;
  switch (primitive) {
    case Primitive::Box:
      meshData = makeBoxMesh(options.size);
      break;
    case Primitive::Sphere:
      meshData = makeSphereMesh(options.radius, options.segments);
      break;
    case Primitive::Cylinder:
      meshData = makeCylinderMesh(options.radius, options.height, options.segments);
      break;
    case Primitive::Plane:
      meshData = makePlaneMesh(options.size);
      break;
    default:
      throw exc::scene::InvalidSceneArgumentError("Unknown primitive kind");
  }
  return add(std::move(meshData), leafOptionsFrom(options));
}

Leaf& RigidNode::add(std::shared_ptr<const Mesh> meshData, const LeafOptions& options)
{
  if (!meshData) {
    throw exc::scene::InvalidSceneArgumentError("Leaf mesh must not be null");
  }
  if (meshData->vertices.empty() || meshData->indices.empty()) {
    throw exc::scene::InvalidSceneArgumentError(
      "Leaf mesh must contain vertices and indices"
    );
  }
  leaves.push_back(std::unique_ptr<Leaf>(new Leaf(std::move(meshData), options, this)));
  return *leaves.back();
}

Leaf& RigidNode::add(
  std::shared_ptr<DynamicMesh> dynamicMeshData,
  const LeafOptions& options
)
{
  if (!dynamicMeshData) {
    throw exc::scene::InvalidSceneArgumentError("Leaf dynamic mesh must not be null");
  }
  leaves.push_back(
    std::unique_ptr<Leaf>(new Leaf(std::move(dynamicMeshData), options, this))
  );
  return *leaves.back();
}

void RigidNode::setPosition(const Vec3& newPosition)
{
  localPosition = newPosition;
}

void RigidNode::setRotation(const Quat& newRotation)
{
  localRotation = normalize(newRotation);
}

void RigidNode::setRotation(const Vec3& eulerRadians)
{
  localRotation = Quat::fromEuler(eulerRadians);
}

void RigidNode::setRotation(const Mat4& rotationMatrix)
{
  localRotation = Quat::fromRotationMatrix(rotationMatrix);
}

Mat4 RigidNode::getWorldMatrix() const
{
  const Mat4 local = Mat4::translation(localPosition) * Mat4::rotation(localRotation);
  if (parent != nullptr) {
    return parent->getWorldMatrix() * local;
  }
  return local;
}

const std::vector<std::unique_ptr<RigidNode>>& RigidNode::getChildren() const
{
  return children;
}

const std::vector<std::unique_ptr<Leaf>>& RigidNode::getLeaves() const
{
  return leaves;
}
