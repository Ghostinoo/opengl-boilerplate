#include <cmath>
#include <memory>
#include <vector>

#include "testSupport.hpp"

#include <gh/exceptions.hpp>
#include <gh/scene.hpp>

namespace
{

constexpr float PI = 3.14159265358979323846f;

} // namespace

int main()
{
  Scene defaultsScene;
  RigidNode& defaultsRoot = defaultsScene.rigid();
  Leaf& defaultBox = defaultsRoot.add(Primitive::Box, PrimitiveOptions{});
  test::checkVec4(defaultBox.getColor(), { 0.8f, 0.8f, 0.8f, 1.0f },
    "primitive defaults: colour");
  test::checkMat4(defaultBox.getWorldMatrix(), Mat4{},
    "primitive defaults: identity transform");
  test::check(defaultBox.getMesh()->vertices.size() == 24,
    "primitive defaults: box has 24 vertices");
  test::check(defaultBox.getMesh()->indices.size() == 36,
    "primitive defaults: box has 36 indices");
  test::check(!defaultBox.getTexture(), "primitive defaults: no texture");
  test::checkVec2(defaultBox.getUVScale(), { 1.0f, 1.0f },
    "primitive defaults: uvScale");
  test::checkVec2(defaultBox.getUVOffset(), { 0.0f, 0.0f },
    "primitive defaults: uvOffset");

  Leaf& defaultSphere = defaultsRoot.add(Primitive::Sphere, PrimitiveOptions{});
  test::check(defaultSphere.getMesh()->vertices.size() == 561,
    "primitive defaults: sphere has 32 segments");
  test::check(defaultSphere.getMesh()->indices.size() == 3072,
    "primitive defaults: sphere triangle count");

  const std::shared_ptr<const Mesh> defaultPlane = makePlaneMesh({ 1.0f, 1.0f });
  Leaf& defaultMeshLeaf = defaultsRoot.add(defaultPlane, LeafOptions{});
  test::checkVec4(defaultMeshLeaf.getColor(), { 0.8f, 0.8f, 0.8f, 1.0f },
    "leaf defaults: colour");
  test::checkMat4(defaultMeshLeaf.getWorldMatrix(), Mat4{},
    "leaf defaults: identity transform");

  Scene scene;
  RigidNode& root = scene.rigid();
  root.setPosition({ 1.0f, 2.0f, 3.0f });
  test::check(root.getChildren().empty(), "new scene root has no children");
  test::check(root.getLeaves().empty(), "new scene root has no leaves");

  RigidNode& child = root.addRigid();
  child.setPosition({ 0.0f, 1.0f, 0.0f });
  child.setRotation(Quat::fromAxisAngle({ 0.0f, 0.0f, 1.0f }, PI * 0.5f));
  test::check(root.getChildren().size() == 1, "root tracks its child node");
  test::checkVec3(
    transformPoint(child.getWorldMatrix(), { 1.0f, 0.0f, 0.0f }),
    { 1.0f, 4.0f, 3.0f },
    "nested node transform composes parent translation and child rotation"
  );

  const Vec4 leafColor{ 0.2f, 0.4f, 0.6f, 1.0f };
  Leaf& leaf = child.add(Primitive::Box, {
    .color = leafColor,
    .position = { 0.0f, 0.0f, 1.0f },
    .rotation = Quat::fromAxisAngle({ 0.0f, 0.0f, 1.0f }, PI * 0.5f)
  });
  test::check(child.getLeaves().size() == 1, "node tracks its leaf");
  test::check(static_cast<bool>(leaf.getMesh()), "primitive leaf owns a mesh");
  test::check(!leaf.getDynamicMesh(), "primitive leaf has no dynamic mesh");
  test::check(!leaf.getTexture(), "primitive leaf has no texture by default");
  test::checkVec2(leaf.getUVScale(), { 1.0f, 1.0f }, "leaf defaults uvScale to 1");
  test::checkVec2(leaf.getUVOffset(), { 0.0f, 0.0f }, "leaf defaults uvOffset to 0");
  test::checkVec4(leaf.getColor(), leafColor, "leaf keeps its colour option");
  test::checkVec3(
    transformPoint(leaf.getWorldMatrix(), { 1.0f, 0.0f, 0.0f }),
    { 0.0f, 3.0f, 4.0f },
    "leaf world matrix composes the full node hierarchy"
  );
  leaf.setColor({ 0.9f, 0.8f, 0.7f, 1.0f });
  test::checkVec4(leaf.getColor(), { 0.9f, 0.8f, 0.7f, 1.0f }, "leaf setColor updates");
  leaf.setPosition({ 0.0f, 0.0f, 0.0f });
  leaf.setRotation(Quat{});
  test::checkVec3(
    transformPoint(leaf.getWorldMatrix(), { 1.0f, 0.0f, 0.0f }),
    { 1.0f, 4.0f, 3.0f },
    "leaf transform setters update the world matrix"
  );

  Leaf& uvLeaf = root.add(Primitive::Plane, {
    .size = { 2.0f, 2.0f, 1.0f },
    .uvScale = { 4.0f, 2.0f },
    .uvOffset = { 0.25f, 0.5f }
  });
  test::check(!uvLeaf.getTexture(), "untextured leaf keeps a null texture");
  test::checkVec2(uvLeaf.getUVScale(), { 4.0f, 2.0f }, "primitive leaf keeps uvScale");
  test::checkVec2(uvLeaf.getUVOffset(), { 0.25f, 0.5f }, "primitive leaf keeps uvOffset");

  Scene rotationScene;
  const Quat rotation = Quat::fromEuler({ 0.3f, 0.4f, 0.5f });
  const Vec3 probe{ 1.0f, 2.0f, 0.5f };
  RigidNode& byQuat = rotationScene.rigid();
  RigidNode& byEuler = rotationScene.rigid();
  RigidNode& byMatrix = rotationScene.rigid();
  byQuat.setRotation(rotation);
  byEuler.setRotation(Vec3{ 0.3f, 0.4f, 0.5f });
  byMatrix.setRotation(Mat4::rotation(rotation));
  const Vec3 expectedPoint = transformPoint(byQuat.getWorldMatrix(), probe);
  test::checkVec3(
    transformPoint(byEuler.getWorldMatrix(), probe),
    expectedPoint,
    "node Euler rotation setter matches quaternion",
    1e-4f
  );
  test::checkVec3(
    transformPoint(byMatrix.getWorldMatrix(), probe),
    expectedPoint,
    "node matrix rotation setter matches quaternion",
    1e-4f
  );

  const std::shared_ptr<const Mesh> sharedMesh = makeBoxMesh({ 1.0f, 1.0f, 1.0f });
  Leaf& leafQuat = byQuat.add(sharedMesh, LeafOptions{});
  Leaf& leafEuler = byEuler.add(sharedMesh, LeafOptions{});
  Leaf& leafMatrix = byMatrix.add(sharedMesh, LeafOptions{});
  leafQuat.setRotation(rotation);
  leafEuler.setRotation(Vec3{ 0.3f, 0.4f, 0.5f });
  leafMatrix.setRotation(Mat4::rotation(rotation));
  test::checkVec3(
    transformPoint(leafEuler.getWorldMatrix(), probe),
    transformPoint(leafQuat.getWorldMatrix(), probe),
    "leaf Euler rotation setter matches quaternion",
    1e-4f
  );
  test::checkVec3(
    transformPoint(leafMatrix.getWorldMatrix(), probe),
    transformPoint(leafQuat.getWorldMatrix(), probe),
    "leaf matrix rotation setter matches quaternion",
    1e-4f
  );
  Leaf& meshUvLeaf = byQuat.add(sharedMesh, LeafOptions{
    .uvScale = { 2.0f, 3.0f },
    .uvOffset = { 0.1f, 0.2f }
  });
  test::check(!meshUvLeaf.getTexture(), "mesh leaf keeps a null texture by default");
  test::checkVec2(meshUvLeaf.getUVScale(), { 2.0f, 3.0f }, "mesh leaf keeps uvScale");
  test::checkVec2(meshUvLeaf.getUVOffset(), { 0.1f, 0.2f }, "mesh leaf keeps uvOffset");

  auto dynamic = std::make_shared<DynamicMesh>(
    std::vector<Vertex>{
      { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
      { { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
      { { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } }
    },
    std::vector<unsigned int>{ 0, 1, 2 }
  );
  Leaf& dynamicLeaf = byQuat.add(dynamic, LeafOptions{});
  test::check(!dynamicLeaf.getMesh(), "dynamic leaf has no static mesh");
  test::check(dynamicLeaf.getDynamicMesh() == dynamic, "dynamic leaf keeps the shared mesh");

  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { root.add(std::shared_ptr<const Mesh>(), LeafOptions{}); },
    "adding a null static mesh throws");
  auto emptyMesh = std::make_shared<Mesh>();
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { root.add(emptyMesh, LeafOptions{}); },
    "adding an empty static mesh throws");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { root.add(std::shared_ptr<DynamicMesh>(), LeafOptions{}); },
    "adding a null dynamic mesh throws");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { root.add(Primitive::Box, PrimitiveOptions{ .size = { 0.0f, 1.0f, 1.0f } }); },
    "adding an invalid primitive throws");

  const Camera defaultCamera;
  test::checkVec3(defaultCamera.getPosition(), { 0.0f, 0.0f, 0.0f }, "default camera position");
  test::checkVec3(rotate(defaultCamera.getRotation(), { 1.0f, 2.0f, 3.0f }),
    { 1.0f, 2.0f, 3.0f }, "default camera rotation is identity");
  test::checkMat4(defaultCamera.getView(), Mat4{}, "default camera view is identity");
  test::checkMat4(
    defaultCamera.getProjection(),
    Mat4::perspective(1.04719755f, 4.0f / 3.0f, 0.1f, 100.0f),
    "default camera projection",
    1e-4f
  );

  const Vec3 eye{ 3.0f, -4.0f, 5.0f };
  const Vec3 target{ 0.0f, 0.0f, 1.0f };
  const Vec3 up{ 0.0f, 0.0f, 1.0f };
  const Mat4 expectedView = Mat4::lookAt(eye, target, up);
  Camera looking;
  looking.lookAt(eye, target, up);
  test::checkVec3(looking.getPosition(), eye, "lookAt sets the camera position");
  test::checkMat4(looking.getView(), expectedView, "lookAt builds the expected view matrix", 1e-3f);

  Camera fromView;
  fromView.setView(expectedView);
  test::checkVec3(fromView.getPosition(), eye, "setView recovers the camera position", 1e-3f);
  test::checkMat4(fromView.getView(), expectedView, "setView reproduces the view matrix", 1e-3f);

  Camera moved;
  moved.setPosition({ 0.0f, 0.0f, 5.0f });
  test::checkVec3(
    transformPoint(moved.getView(), { 0.0f, 0.0f, 0.0f }),
    { 0.0f, 0.0f, -5.0f },
    "setPosition updates the view"
  );
  moved.setRotation(Quat::fromAxisAngle({ 0.0f, 0.0f, 1.0f }, PI * 0.5f));
  test::checkVec3(
    transformPoint(moved.getView(), { 1.0f, 0.0f, 0.0f }),
    { 0.0f, -1.0f, -5.0f },
    "setRotation updates the view"
  );

  Camera validated;
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { validated.setPerspective(0.0f, 1.0f, 0.1f, 100.0f); },
    "camera rejects zero field of view");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { validated.setPerspective(PI, 1.0f, 0.1f, 100.0f); },
    "camera rejects field of view >= pi");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { validated.setPerspective(1.0f, 0.0f, 0.1f, 100.0f); },
    "camera rejects zero aspect");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { validated.setPerspective(1.0f, 1.0f, 0.0f, 100.0f); },
    "camera rejects zero near plane");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { validated.setPerspective(1.0f, 1.0f, 10.0f, 10.0f); },
    "camera rejects far <= near");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { validated.setAspect(0.0f); }, "camera rejects zero aspect update");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { validated.lookAt({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }); },
    "lookAt rejects coincident eye and target");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { validated.lookAt({ 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }); },
    "lookAt rejects up parallel to the view direction");

  FreeCameraController freeCamera;
  freeCamera.setMoveSpeed(5.0f);
  freeCamera.setMouseSensitivity(0.01f);
  freeCamera.setYawPitch(0.5f, -0.2f);
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { freeCamera.setMoveSpeed(0.0f); }, "free camera rejects zero move speed");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { freeCamera.setMoveSpeed(-1.0f); }, "free camera rejects negative move speed");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { freeCamera.setMouseSensitivity(0.0f); },
    "free camera rejects zero mouse sensitivity");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { freeCamera.setMouseSensitivity(-0.1f); },
    "free camera rejects negative mouse sensitivity");

  RigidNode& followTarget = scene.rigid();
  FollowCameraController follow(followTarget, 4.0f);
  follow.setDistance(3.0f);
  follow.setYawPitch(0.0f, 0.0f);
  follow.setMouseSensitivity(0.01f);
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { follow.setDistance(0.0f); }, "follow camera rejects zero distance");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { follow.setDistance(-1.0f); }, "follow camera rejects negative distance");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { follow.setMouseSensitivity(0.0f); },
    "follow camera rejects zero mouse sensitivity");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { follow.setMouseSensitivity(-0.1f); },
    "follow camera rejects negative mouse sensitivity");
  test::expectError<exc::scene::InvalidSceneArgumentError>(
    [&] { FollowCameraController bad(followTarget, 0.0f); },
    "follow camera rejects zero initial distance");

  return test::finish("scene");
}
