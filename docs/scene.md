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

enum class DrawMode
{
  Triangles,
  Lines,
  LineStrip,
  LineLoop,
  Points
};

struct Mesh
{
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;
  DrawMode drawMode = DrawMode::Triangles;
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
| `makeLineMesh(const std::vector<Vec3>& points, bool closed = false)` | Polyline through `points` (at least 2); open (`LineStrip`) or closed (`LineLoop`). |
| `makeLineSegmentsMesh(const std::vector<Vec3>& points)` | Independent line segments; `points` are endpoint pairs (even count, at least 2); `Lines`. |
| `makePointCloudMesh(const std::vector<Vec3>& points)` | Point cloud (at least 1 point); `Points`. |

The Box/Sphere/Cylinder/Plane factories produce closed indexed triangle meshes
with unit-length outward normals (sphere poles contain degenerate triangles at
the duplicated pole ring). The line and point factories produce non-triangle
draw modes.

### Lines and points

`DrawMode` selects how a geometry's index list is drawn: `Triangles`
(`GL_TRIANGLES`), `Lines` (`GL_LINES`), `LineStrip` (`GL_LINE_STRIP`),
`LineLoop` (`GL_LINE_LOOP`) or `Points` (`GL_POINTS`). Primitives and loaded
meshes are `Triangles`; the line/point factories above produce the other
modes. The index list of a line/point mesh is simply `0, 1, 2, ...`; the
vertex normal is unused (`(0, 0, 1)`).

The scene shader draws lines and points **unlit** (their color is used
directly) and triangle geometry lit. Lines are 1 pixel wide; points are drawn
at 3 pixels (`glPointSize(3)`). There are no grid/axis convenience factories
yet; compose them from `makeLineMesh` / `makeLineSegmentsMesh`.

```cpp
std::vector<Vec3> trajectory = { { 0, 0, 0 }, { 1, 0, 0 }, { 1, 1, 0 } };
node.add(makeLineMesh(trajectory), { .color = { 0.2f, 0.8f, 1.0f, 1.0f } });
node.add(makePointCloudMesh({ { 0, 0, 1 }, { 0.5f, 0, 1.5f } }), {
  .color = { 1.0f, 0.85f, 0.2f, 1.0f }
});
```

### `DynamicMesh`

`Mesh` is immutable and shared. For geometry whose vertices or indices change
during the simulation, use a `DynamicMesh` and keep the `shared_ptr` you added
to the leaf:

```cpp
class DynamicMesh
{
public:
  DynamicMesh(
    std::vector<Vertex> newVertices,
    std::vector<unsigned int> newIndices,
    DrawMode newDrawMode = DrawMode::Triangles
  );

  void setVertices(std::vector<Vertex> newVertices);
  void setIndices(std::vector<unsigned int> newIndices);
  void setGeometry(std::vector<Vertex> newVertices, std::vector<unsigned int> newIndices);

  const std::vector<Vertex>& getVertices() const;
  const std::vector<unsigned int>& getIndices() const;
  DrawMode getDrawMode() const;
  std::uint64_t getRevision() const;
};
```

- A dynamic mesh is indexed geometry with a fixed `DrawMode` (set at
  construction). Vertices and indices must be non-empty and every index must
  be in range; for `Triangles` the index count must be a multiple of 3 and for
  `Lines` it must be even. Invalid input throws
  `exc::scene::InvalidSceneArgumentError` and leaves the previous geometry
  untouched.
- Each successful setter bumps `getRevision()`. The renderer notices the
  revision on the next `Scene::draw`:
  - same vertex and index counts: the existing GPU buffers are updated with
    `glNamedBufferSubData` (no reallocation, no VAO rebuild);
  - changed counts: the same VBO/EBO are reallocated with `glNamedBufferData`
    (still no VAO rebuild).
- To add one: `auto dynamic = std::make_shared<DynamicMesh>(vertices, indices);`
  then `node.add(dynamic, LeafOptions{...});`. Keep `dynamic` to modify it
  later. `std::make_shared<DynamicMesh>(vertices, indices)` needs both
  arguments to already be `std::vector`s (a braced list does not deduce
  through `make_shared`).
- Normals are not recomputed automatically; update the `Vertex::normal` values
  together with the positions.

### Loading meshes (OBJ/STL)

```cpp
std::shared_ptr<const Mesh> loadObjMesh(const std::string& path);
std::shared_ptr<const Mesh> loadStlMesh(const std::string& path);
```

Both loaders read a file and return an immutable indexed triangle `Mesh`; add
it to a node like any other mesh:

```cpp
node.add(loadObjMesh("models/robot.obj"), LeafOptions{
  .color = { 0.8f, 0.8f, 0.8f, 1.0f },
  .position = { 0.0f, 0.0f, 0.0f }
});
```

Missing or unreadable files, malformed data and files without usable triangles
throw `exc::scene::MeshLoadError` (the message includes the path, and the OBJ
line for syntax errors).

`loadObjMesh`:

- Supports `v`, `vn` and `f` with corners in `v`, `v/vt`, `v//vn` and
  `v/vt/vn` form, positive indices and negative (relative) indices.
- Polygons are fan-triangulated. `vt`, `o`, `g`, `s`, `mtllib`, `usemtl`,
  comments and unknown directives are ignored.
- Uses the supplied `vn` normals (normalized); when a corner has no normal (or
  the normal is zero) it uses the face normal computed from the face polygon
  (Newell's method), giving flat shading for that face.
- Does not deduplicate vertices: every triangle corner is written as its own
  vertex (3 vertices per triangle), so smooth normals still interpolate
  correctly.

`loadStlMesh`:

- Detects binary STL by its exact size (80-byte header + 4-byte triangle count
  + 50 bytes per triangle; little-endian decoded portably); anything else is
  parsed as ASCII STL.
- Supports ASCII files with one or more solids. Stored facet normals are
  ignored; each triangle's normal is computed from its vertex winding
  (right-hand rule). Degenerate zero-area triangles are skipped.

Limits: no UVs, materials, smoothing groups or vertex colors; no unit or axis
conversion (files are taken as authored; the scene world is Z-up); no support
for OBJ lines/points; files are loaded fully into memory.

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
  Leaf& add(std::shared_ptr<DynamicMesh> dynamicMeshData, const LeafOptions& options);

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
- `add(dynamicMesh, LeafOptions{...})` attaches a dynamic mesh (non-null); the
  leaf keeps it alive and the renderer follows its revisions.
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
  const std::shared_ptr<DynamicMesh>& getDynamicMesh() const;
  Mat4 getWorldMatrix() const;
};
```

Exactly one of `getMesh()` / `getDynamicMesh()` is non-null: static leaves
return the immutable mesh, dynamic leaves return the dynamic mesh.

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
- The renderer caches one VAO/VBO/EBO per unique `Mesh` pointer (static,
  `BufferUsage::StaticDraw`) and one per unique `DynamicMesh` pointer (dynamic,
  `BufferUsage::DynamicDraw`), and owns the scene `ShaderProgram`. Static
  meshes are uploaded once; dynamic meshes are updated on revision change as
  described above. Cache entries live until the `Scene` is destroyed (no
  removal/pruning yet). `Scene` can be constructed and configured without a
  context; the first `draw` creates those GL objects. `managers::Window` owns
  the GL context, so declare it before the `Scene`; the `Scene` is then
  destroyed first. For each leaf `uLit` is set to 0 for lines/points and 1 for
  triangles.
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
```

- A camera is a pose (position + rotation) plus projection parameters. Its
  local axes are the OpenGL camera convention: -Z is forward, +Y is up, +X is
  right. The view matrix is the inverse of the camera world transform;
  `setPosition` / `setRotation` therefore behave like a node in translation
  and rotation (the static/manual camera). Rotation overloads accept a `Quat`,
  an Euler `Vec3` (P1 order) or a `Mat4` pure rotation.
- `lookAt(eye, target, up = +Z)` sets the pose to look from `eye` to `target`.
  `setView` goes the other way and recovers the pose from a rigid view matrix
  (it assumes the matrix is the inverse of a rigid camera transform).
- Defaults: identity pose (at the origin looking down world -Z with +Y up —
  not Z-up friendly; use `lookAt` or a controller), field of view 60 degrees
  (1.04719755 rad), aspect 4:3, near 0.1, far 100.
- `setPerspective` validates its arguments (`fovY` in (0, pi), positive aspect,
  positive near plane, far > near); errors throw
  `exc::scene::InvalidSceneArgumentError`. `setAspect` requires a positive
  aspect. Its default 4:3 is not derived from the window: call
  `setAspect(width / height)` or `setPerspective(..., width / height, ...)`.
- `lookAt` rejects coincident eye/target and an up vector parallel to the view
  direction.

### `FreeCameraController`

```cpp
class FreeCameraController
{
public:
  void update(Camera& camera, managers::Window& window, float dt);
  void setMoveSpeed(float newMoveSpeed);
  void setMouseSensitivity(float newMouseSensitivity);
  void setYawPitch(float newYaw, float newPitch);
};
```

Free-fly camera. `update(camera, window, dt)` consumes the frame's input from
`window` and updates the camera pose:

- W/S move forward/backward along the view direction, A/D strafe left/right.
- Shift moves up and Ctrl moves down along world +Z / -Z (left and right
  variants both work).
- Mouse movement rotates the view only while the cursor is captured; the
  controller does not capture it itself — call
  `window.setCursorCaptured(true)` (and `false` to release).
- `(yaw, pitch) = (0, 0)` looks along world +Y with world +Z up. Positive pitch
  looks up; pitch is clamped to ±89 degrees.
- Defaults: move speed 3 units/s, mouse sensitivity 0.0025 rad/pixel. `dt` is
  in seconds and must not be negative. Call `update` before drawing and call
  `window.update()` every frame so button and mouse events are current.

### `FollowCameraController`

```cpp
class FollowCameraController
{
public:
  explicit FollowCameraController(const RigidNode& targetNode, float initialDistance = 5.0f);

  void update(Camera& camera, managers::Window& window);
  void setDistance(float newDistance);
  void setYawPitch(float newYaw, float newPitch);
  void setMouseSensitivity(float newSensitivity);
};
```

Node-follow camera. The camera lives in the target node's frame: it orbits the
node's origin, with its local up equal to the target frame's +Z, and follows
every translation/rotation of the node. `update(camera, window)` consumes the
frame's input from `window`, recomputes the camera pose from the target's
current world matrix and leaves the camera's projection unchanged. Call it
after updating node transforms and before drawing. The target node must
outlive the controller.

- Scroll wheel zooms: `distance *= 0.9^scroll`, clamped to [0.1, 1000].
- Dragging with the left mouse button (only while the cursor is not captured)
  orbits: horizontal movement changes yaw; dragging downward raises the camera
  (tilts the view down) and dragging upward lowers it (vertical orbit is
  inverted relative to free-look). Pitch is clamped to ±89 degrees.
- Defaults: distance 5, yaw 45 degrees, pitch 30 degrees, mouse sensitivity
  0.005 rad/pixel. `setDistance` requires a positive distance; `setYawPitch`
  clamps the pitch.
- Like the free camera, it takes a `managers::Window&` for input; call
  `window.update()` each frame.

## Example

```cpp
#include <chrono>
#include <cmath>
#include <gh/helpers/managers.hpp>
#include <gh/scene.hpp>

managers::Window window(800, 600, "Scene example", false);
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

const auto startTime = std::chrono::steady_clock::now();
while (!window.shouldClose()) {
  const float elapsed = std::chrono::duration<float>(
    std::chrono::steady_clock::now() - startTime
  ).count();
  const float angle = 0.5f * std::sin(elapsed);
  pendulum.setRotation(Quat::fromAxisAngle({ 0.0f, 1.0f, 0.0f }, angle));
  scene.draw(camera);
  window.update();
}
```

See [examples/simple.cpp](../examples/simple.cpp) for the complete runnable
version; `src/main.cpp` follows the same structure.

### Camera controllers example

```cpp
// Continuing from the example above (window, scene, camera, pendulum, startTime).
// Free-fly camera:
FreeCameraController freeCamera;
window.setCursorCaptured(true);
camera.setPosition({ 0.0f, -4.0f, 2.0f });

const auto startTime = std::chrono::steady_clock::now();
auto previousTime = startTime;
while (!window.shouldClose()) {
  const auto now = std::chrono::steady_clock::now();
  const float dt = std::chrono::duration<float>(now - previousTime).count();
  previousTime = now;
  freeCamera.update(camera, window, dt);

  scene.draw(camera);
  window.update();
}

// Node-follow camera on the pendulum node:
FollowCameraController follow(pendulum, 4.0f);
while (!window.shouldClose()) {
  const float elapsed = std::chrono::duration<float>(
    std::chrono::steady_clock::now() - startTime
  ).count();
  const float angle = 0.5f * std::sin(elapsed);
  pendulum.setRotation(Quat::fromAxisAngle({ 0.0f, 1.0f, 0.0f }, angle));
  follow.update(camera, window);
  scene.draw(camera);
  window.update();
}
```

## Errors

| Exception | Raised when |
|---|---|
| `exc::scene::InvalidSceneArgumentError` | Non-positive primitive dimensions, fewer than 3 segments, invalid line/point inputs (too few points, odd segment count, empty point cloud), null or empty leaf mesh, null `DynamicMesh`, empty/out-of-range `DynamicMesh` geometry or wrong index count for its draw mode, invalid camera perspective arguments, degenerate `lookAt`, invalid controller settings (speed, sensitivity, distance, negative `dt`). |
| `exc::scene::MeshLoadError` | OBJ/STL file cannot be opened, is malformed, or contains no usable triangles (including degenerate-only STL files). |
| `exc::shaders::ShaderCreationError` / `ShaderCompilationError` / `ShaderProgramLinkingError` | The scene shaders cannot be loaded, compiled or linked when the renderer is first created. |
| `exc::shaders::LocationNotFoundInProgramError` | A scene shader is missing an attribute/uniform the renderer expects (should not happen with the shipped `shaders/scene.*`). |

All derive from `exc::base::AppError`; see [Exceptions](exceptions.md).

## Current limits

- Camera controllers have no smoothing, collision or inertia; their key/mouse
  bindings and the follow-camera orbit semantics are project defaults (P5/P6,
  pending owner confirmation). There is no key to toggle cursor capture.
- No node/leaf removal, naming, lookup, visibility or scaling.
- Primitives: Box, Sphere, Cylinder, Plane, lines (strip/loop/segments) and
  point clouds. Lines are unlit 1-pixel lines and points are 3 pixels; there
  are no line-width/point-size controls and no grid/axes helpers yet.
- Fixed lighting: one directional sun + ambient; no point lights, specular,
  shadows, textures or transparency sorting; face culling is disabled.
- The scene `Vertex` has no UVs and the scene shader has no samplers;
  `Texture` is a low-level module only (see [Textures](textures.md)).
- `Scene::draw` does not set the viewport; `managers::Window` keeps it at the
  framebuffer size (initialized and updated on resize). Camera aspect ratios
  are not synchronized automatically. `Scene::draw` does not reset GL state
  after drawing.
- Shader paths are relative to the working directory.
- No frustum culling; world matrices are recomputed per leaf each draw.
- Dynamic meshes keep a fixed `DrawMode` chosen at construction; no triangle
  strips/fans or adjacency modes; normals are not recomputed automatically.

## Related

- [Math](math.md) for transforms, `lookAt`, `perspective` and Euler order.
- [Uniform](uniform.md) for how the renderer submits values.
- [Buffers and VAOs](buffers.md) and [Shaders](shaders.md) for the low-level
  layer under the scene.
