# Scene

Header: `<gh/scene.hpp>` (includes `<gh/math.hpp>`).

The scene layer is the high-level way to draw a simulation. It is a tree of
rigid-node frames with geometry leaves. Your application owns the simulation
and updates transforms; `scene.draw(camera)` clears the frame, enables depth
testing and draws every leaf with one directional sun plus ambient light.

The scene graph itself (nodes, leaves, meshes, camera math) is CPU-only and can
be built without a GL context. `Scene::draw` needs a current GL context and
the shader files `shaders/scene.vert` / `shaders/scene.frag` (loaded relative
to the working directory, so run from the repository root as the demo does).

## World and transforms

- Right-handed coordinates. X/Y are the ground plane, Z is height; camera up
  defaults to +Z.
- A `RigidNode` is a frame / rigid body. Its local transform is
  `translation(position) * rotation(quaternion)` relative to its parent;
  moving or rotating it moves its whole subtree (child nodes and leaves).
  Root nodes are created with `Scene::rigid()`, child nodes with
  `node.addRigid()`.
- A `Leaf` is geometry placed in its parent node's frame. Leaves cannot have
  children. Its local transform is also `translation(position) * rotation(...)`.
  World transforms compose down the tree:
  `world(node) = world(parent) * local(node)` and
  `world(leaf) = world(parentNode) * local(leaf)`.
- Rigid transforms have no scale. Primitive sizes come from the primitive's
  creation options.
- Rotation setters accept all three forms: a `Quat`, an Euler-angle `Vec3`
  (radians; roll X, pitch Y, yaw Z, applied in that order: the provisional P1
  convention), or a `Mat4` (the rotation part is extracted; the matrix must be
  a pure rotation). A quaternion is normalized on input.
- Transforms take effect immediately; there is no dirty/cache layer.
  `getWorldMatrix()` computes the current world matrix from the tree.

## Geometry

```cpp
struct Vertex
{
  Vec3 position;
  Vec3 normal;
};

struct Mesh
{
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;
};
```

`Mesh` is immutable once created (leaves hold `std::shared_ptr<const Mesh>`).
Procedural factories validate their arguments and throw
`exc::scene::InvalidSceneArgumentError`:

| Factory | Result |
|---|---|
| `makeBoxMesh(const Vec3& size)` | Box centered at the origin, extents `size.x/y/z`. |
| `makeSphereMesh(float radius, int segments = 32)` | UV sphere centered at the origin, `segments` around (minimum 3). |
| `makeCylinderMesh(float radius, float height, int segments = 32)` | Cylinder centered at the origin, axis along +Z. |
| `makePlaneMesh(const Vec3& size)` | Rectangle in the local XY plane at z = 0, dimensions `size.x` by `size.y`, normal +Z (single-sided). |

All primitives are closed/indexed triangle meshes with unit-length outward
normals (sphere poles contain degenerate triangles at the duplicated pole
ring).

### Primitives and options

```cpp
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
};
```

Fields used per primitive:

| Primitive | Size fields | Notes |
|---|---|---|
| `Box` | `size` | centered, extents x/y/z. |
| `Sphere` | `radius`, `segments` | centered. |
| `Cylinder` | `radius`, `height`, `segments` | centered, axis +Z. |
| `Plane` | `size.x`, `size.y` | local XY, normal +Z. |

`color`, `position`, `rotation` apply to every primitive. Remember C++'s
designated-initializer rule: fields must be listed in declaration order
(`color`, `position`, `rotation`, `radius`, `height`, `size`, `segments`).
A `.color`-only initializer such as `{ .color = grey }` is valid and uses all
other defaults.

## Nodes and leaves

```cpp
class RigidNode
{
public:
  RigidNode& addRigid();
  Leaf& add(Primitive primitive, const PrimitiveOptions& options);
  Leaf& add(std::shared_ptr<const Mesh> meshData, const LeafOptions& options);

  void setPosition(const Vec3& newPosition);
  void setRotation(const Quat& newRotation);
  void setRotation(const Vec3& eulerRadians);
  void setRotation(const Mat4& rotationMatrix);

  Mat4 getWorldMatrix() const;
  const std::vector<std::unique_ptr<RigidNode>>& getChildren() const;
  const std::vector<std::unique_ptr<Leaf>>& getLeaves() const;
};
```

- `add(Primitive, ...)` builds the primitive mesh and returns the new leaf.
- `add(mesh, LeafOptions{...})` attaches a caller-provided mesh (for future
  OBJ/STL loaders or shared geometry); the mesh must be non-null and contain
  vertices and indices.
- `addRigid()` creates a child rigid node in this node's frame and returns it.
- Nodes and leaves never move in memory; returned references and pointers stay
  valid while the scene lives. There is no removal API yet. Nodes/leaves are
  non-copyable and non-movable.

```cpp
class Leaf
{
public:
  void setColor(const Vec4& newColor);
  void setPosition(const Vec3& newPosition);
  void setRotation(const Quat& newRotation);
  void setRotation(const Vec3& eulerRadians);
  void setRotation(const Mat4& rotationMatrix);

  const Vec4& getColor() const;
  const std::shared_ptr<const Mesh>& getMesh() const;
  Mat4 getWorldMatrix() const;
};
```

## Scene

```cpp
class Scene
{
public:
  RigidNode& rigid();
  void draw(const Camera& camera);

  void setBackgroundColor(const Vec4& newColor);
  void setSunDirection(const Vec3& direction);
  void setSunColor(const Vec3& newColor);
  void setAmbient(const Vec3& newAmbient);
};
```

- `rigid()` creates a root-level rigid node (the world frame) and returns it.
- `draw(camera)` lazily creates the renderer on the first call, then:
  enables depth testing (`GL_LESS`), disables face culling, clears color and
  depth using the background color, binds the scene shader, sets the camera
  view-projection, sun and ambient uniforms, and draws every leaf in the tree.
  It leaves the GL state as set (depth test on, face culling off).
- Defaults: background `{0.10, 0.12, 0.15, 1}`, sun direction
  `{0.4, -0.6, 0.8}` (normalized on draw), sun color `{1, 1, 1}`, ambient
  `{0.2, 0.2, 0.2}`.
- Lighting: `normal = normalize(mat3(model) * vertexNormal)`,
  `rgb = color.rgb * (ambient + sunColor * max(dot(normal, normalize(sunDirection)), 0))`.
  `sunDirection` is the world-space direction from surfaces toward the sun
  (parallel rays, infinitely distant); the shader only uses diffuse light.
  Normals use the model matrix's rotation, which is valid because scene
  transforms are rigid (no scale).
- The renderer caches one VAO/VBO/EBO per unique `Mesh` pointer and owns the
  scene `ShaderProgram`. `Scene` can be constructed and configured without a
  context; the first `draw` creates those GL objects, so destroy the `Scene`
  while the GL context is still current (before `managers::window::destroy`).
- `Scene` is non-copyable and movable (`noexcept`); moving keeps node addresses
  valid. Drawing is depth-tested with no sorting, blending or shadows.

## Camera

```cpp
class Camera
{
public:
  Camera();

  void setPerspective(float newFovY, float newAspect, float newNearPlane, float newFarPlane);
  void setAspect(float newAspect);
  void lookAt(const Vec3& eye, const Vec3& target, const Vec3& up = { 0.0f, 0.0f, 1.0f });
  void setView(const Mat4& newView);

  const Mat4& getView() const;
  const Mat4& getProjection() const;
  Mat4 getViewProjection() const;
};
```

- The camera is currently a manual camera: you set the view with `lookAt` (or
  `setView`) and the projection with `setPerspective` (or `setAspect`).
  Defaults: field of view 60 degrees (1.04719755 rad), aspect 4:3, near 0.1,
  far 100, view identity (at the origin looking down -Z with +Y up).
- `setPerspective` validates its arguments (`fovY` in (0, pi), positive aspect,
  positive near plane, far > near); errors throw
  `exc::scene::InvalidSceneArgumentError`. `setAspect` requires a positive
  aspect. Its default 4:3 is not derived from the window: call
  `setAspect(width / height)` or `setPerspective(..., width / height, ...)`.
- `lookAt` rejects coincident eye/target and an up vector parallel to the view
  direction.
- Free-fly and node-follow camera controllers are not implemented yet.

## Example

```cpp
#include <cmath>
#include <gh/helpers/managers.hpp>
#include <gh/scene.hpp>

// Window already initialized by managers::window::init.
Scene scene;
Camera camera;
camera.setPerspective(1.04719755f, 800.0f / 600.0f, 0.1f, 100.0f);
camera.lookAt({ 3.0f, 3.0f, 2.5f }, { 0.0f, 0.0f, 1.0f });

RigidNode& pendulum = scene.rigid();
pendulum.setPosition({ 0.0f, 0.0f, 1.5f });
pendulum.add(Primitive::Cylinder, {
  .color = { 0.65f, 0.65f, 0.65f, 1.0f },
  .position = { 0.0f, 0.0f, -0.5f },
  .radius = 0.05f,
  .height = 1.0f
});
pendulum.add(Primitive::Sphere, {
  .color = { 1.0f, 0.5f, 0.1f, 1.0f },
  .position = { 0.0f, 0.0f, -1.0f },
  .radius = 0.12f
});

RigidNode& ground = scene.rigid();
ground.add(Primitive::Plane, {
  .color = { 0.25f, 0.27f, 0.30f, 1.0f },
  .size = { 8.0f, 8.0f, 1.0f }
});

while (!managers::window::shouldClose()) {
  pendulum.setRotation(Quat::fromAxisAngle({ 0.0f, 1.0f, 0.0f }, angle));
  scene.draw(camera);
  managers::window::update();
}
```

This is the demo in `src/main.cpp` (the angle comes from a sine wave there).

## Errors

| Exception | Raised when |
|---|---|
| `exc::scene::InvalidSceneArgumentError` | Non-positive primitive dimensions, fewer than 3 segments, null or empty leaf mesh, invalid camera perspective arguments, degenerate `lookAt`. |
| `exc::shaders::ShaderCreationError` / `ShaderCompilationError` / `ShaderProgramLinkingError` | The scene shaders cannot be loaded, compiled or linked when the renderer is first created. |
| `exc::shaders::LocationNotFoundInProgramError` | A scene shader is missing an attribute/uniform the renderer expects (should not happen with the shipped `shaders/scene.*`). |

All derive from `exc::base::AppError`; see [Exceptions](exceptions.md).

## Current limits

- Manual camera only; free-fly (W/A/S/D/Ctrl/Shift + mouse), node-follow (scroll
  distance) and the static node-like camera mode are the next camera step.
- No node/leaf removal, naming, lookup, visibility or scaling.
- Primitives: Box, Sphere, Cylinder, Plane only; no lines, grids or axes yet.
- Fixed lighting: one directional sun + ambient; no point lights, specular,
  shadows, textures or transparency sorting; face culling is disabled.
- `Scene::draw` does not set the viewport; it relies on the current viewport
  (window-sized by default). It does not reset GL state after drawing.
- Shader paths are relative to the working directory.
- No frustum culling; world matrices are recomputed per leaf each draw.

## Related

- [Math](math.md) for transforms, `lookAt`, `perspective` and Euler order.
- [Uniform](uniform.md) for how the renderer submits values.
- [Buffers and VAOs](buffers.md) and [Shaders](shaders.md) for the low-level
  layer under the scene.
