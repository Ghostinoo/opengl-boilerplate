# Math

Header: `<gh/math.hpp>`. Header-only declarations, implementations in
`lib/gh/math/`. No GL calls and no OpenGL context required.

The module is the math backend for the scene layer: vectors, quaternions and
4x4 matrices. It has no external dependency.

## Conventions

- Right-handed coordinates. For the boilerplate's scenes, X/Y are the ground
  plane and Z is height (camera up is +Z).
- Angles are radians everywhere.
- Vectors and quaternions are plain aggregates with public fields; matrices are
  column-major, matching OpenGL.
- `Quat` defaults to identity `(0, 0, 0, 1)`; `Mat4` defaults to identity.
- Quaternion composition uses Hamilton product order: `a * b` applies `b`
  first, then `a`. `rotate(q, v)` expects a normalized `q`.
- Euler angles are `(x = roll, y = pitch, z = yaw)` and are applied in that
  order: roll about X, then pitch about Y, then yaw about Z. Equivalently
  `q = qYaw * qPitch * qRoll` and `R = Rz * Ry * Rx`.
- Degenerate inputs do not throw: `normalize` of a zero vector returns zero,
  `normalize` of a zero quaternion returns identity, and
  `Quat::fromAxisAngle` with a zero axis returns identity.

## Vectors

```cpp
struct Vec2 { float x = 0; float y = 0; };
struct Vec3 { float x = 0; float y = 0; float z = 0; };
struct Vec4 { float x = 0; float y = 0; float z = 0; float w = 0; };
```

All three provide `+`, unary `-`, `*`/`/` by a scalar (scalar on either side
for vector-scalar multiplication), and `+=`, `-=`, `*=`.

`Vec3` additionally provides:

| Function | Result |
|---|---|
| `float dot(const Vec3& a, const Vec3& b)` | Dot product. |
| `Vec3 cross(const Vec3& a, const Vec3& b)` | Cross product. |
| `float length(const Vec3& v)` | Euclidean length. |
| `Vec3 normalize(const Vec3& v)` | Unit vector, or zero for a zero vector. |

## Quaternions

```cpp
struct Quat { float x = 0; float y = 0; float z = 0; float w = 1; };
```

| Function | Result |
|---|---|
| `Quat::fromAxisAngle(const Vec3& axis, float radians)` | Rotation about `axis` (normalized internally). |
| `Quat::fromEuler(const Vec3& eulerRadians)` | Roll/pitch/yaw rotation, order described above. |
| `Quat::fromRotationMatrix(const Mat4& matrix)` | Extracts the rotation part (upper-left 3x3, assumed pure rotation); translation is ignored. |
| `Quat normalize(const Quat& q)` | Unit quaternion (identity for a zero quaternion). |
| `Quat conjugate(const Quat& q)` | Inverse rotation for a unit quaternion (negates x/y/z). |
| `Quat operator*(const Quat& a, const Quat& b)` | Composition; `b` is applied first. |
| `Vec3 rotate(const Quat& q, const Vec3& v)` | Rotates `v` by `q`. |

`Quat::fromEuler` takes radians and uses the roll X → pitch Y → yaw Z order
described above. Use `Mat4::rotation` or explicit quaternion composition if
another order is needed.

## Matrices

```cpp
struct Mat4
{
  std::array<float, 16> elements = { /* identity */ };
};
```

`elements` is column-major: `elements[column * 4 + row]`. Pass
`elements.data()` to `glUniformMatrix4fv` with `transpose = GL_FALSE`.

| Function | Result |
|---|---|
| `Mat4::translation(const Vec3& offset)` | Translation matrix. |
| `Mat4::scaling(const Vec3& factors)` | Non-uniform scale matrix. |
| `Mat4::rotation(const Quat& q)` | Rotation matrix; the quaternion is normalized. |
| `Mat4::perspective(float fovY, float aspect, float nearPlane, float farPlane)` | Right-handed OpenGL perspective projection (clip Z in [-1, 1]); `fovY` in radians. |
| `Mat4::lookAt(const Vec3& eye, const Vec3& target, const Vec3& up)` | Right-handed view matrix. `up` must not be parallel to the view direction. |
| `Mat4 operator*(const Mat4& a, const Mat4& b)` | Matrix product; `b` is applied first. |
| `Vec4 operator*(const Mat4& m, const Vec4& v)` | Full 4-component transform (clip-space math). |
| `Vec3 transformPoint(const Mat4& m, const Vec3& p)` | Affine point transform (w = 1). No perspective divide. |
| `Vec3 transformDirection(const Mat4& m, const Vec3& d)` | Direction transform (w = 0). |

Precondition: `aspect > 0`, `0 < nearPlane < farPlane`, and a non-degenerate
`lookAt` frame. These are caller responsibilities; the functions do not throw.

## Example

```cpp
#include <gh/math.hpp>

// A pendulum in the Z-up world: rotate a point from the pivot frame.
const Quat tilt = Quat::fromEuler({ 0.0f, 0.0f, angle });   // yaw is Z
const Vec3 tipLocal{ 0.0f, 0.0f, rodLength };              // along +Z

// Matrices are built by multiplying and then transforming:
const Mat4 model = Mat4::translation(pivotWorld) * Mat4::rotation(tilt);
const Vec3 tip = transformPoint(model, tipLocal);

const Mat4 view = Mat4::lookAt({ 3.0f, 2.0f, 3.0f }, { 0.0f, 0.5f, 0.0f }, { 0.0f, 0.0f, 1.0f });
const Mat4 projection = Mat4::perspective(1.0472f, 16.0f / 9.0f, 0.1f, 100.0f);
```

## Current limits

- No inverse, transpose or normal-matrix helpers (rigid transforms do not need
  them yet; shaders can derive `mat3(model)` while transforms stay rigid).
- No `Mat3`, no vector comparison operators, no `length`/`normalize` for
  `Vec2`/`Vec4`.
- No SIMD; float precision only.
- `perspective` and `lookAt` assume valid inputs (see preconditions).

## Related

- [Uniform](uniform.md) submits these types (and scalars) to shaders.
- [Buffers and VAOs](buffers.md) hold the vertex data that matrices transform.
