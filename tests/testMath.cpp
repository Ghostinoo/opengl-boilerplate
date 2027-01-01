#include <cmath>

#include "testSupport.hpp"

namespace
{

constexpr float PI = 3.14159265358979323846f;

} // namespace

int main()
{
  const Vec2 a2{ 1.0f, 2.0f };
  const Vec2 b2{ 3.0f, -1.0f };
  test::checkVec2(a2 + b2, { 4.0f, 1.0f }, "Vec2 addition");
  test::checkVec2(a2 - b2, { -2.0f, 3.0f }, "Vec2 subtraction");
  test::checkVec2(-a2, { -1.0f, -2.0f }, "Vec2 negation");
  test::checkVec2(a2 * 2.0f, { 2.0f, 4.0f }, "Vec2 scalar multiply");
  test::checkVec2(2.0f * a2, { 2.0f, 4.0f }, "Vec2 scalar multiply (left)");
  test::checkVec2(a2 / 2.0f, { 0.5f, 1.0f }, "Vec2 scalar divide");
  Vec2 inPlace2 = a2;
  inPlace2 += b2;
  test::checkVec2(inPlace2, { 4.0f, 1.0f }, "Vec2 operator+=");
  inPlace2 -= b2;
  test::checkVec2(inPlace2, { 1.0f, 2.0f }, "Vec2 operator-=");
  inPlace2 *= 3.0f;
  test::checkVec2(inPlace2, { 3.0f, 6.0f }, "Vec2 operator*=");

  const Vec3 a3{ 1.0f, 2.0f, 3.0f };
  const Vec3 b3{ 4.0f, -5.0f, 6.0f };
  test::checkVec3(a3 + b3, { 5.0f, -3.0f, 9.0f }, "Vec3 addition");
  test::checkVec3(a3 - b3, { -3.0f, 7.0f, -3.0f }, "Vec3 subtraction");
  test::checkVec3(-a3, { -1.0f, -2.0f, -3.0f }, "Vec3 negation");
  test::checkVec3(a3 * 2.0f, { 2.0f, 4.0f, 6.0f }, "Vec3 scalar multiply");
  test::checkVec3(a3 / 2.0f, { 0.5f, 1.0f, 1.5f }, "Vec3 scalar divide");
  test::checkNear(dot(a3, b3), 12.0f, 1e-5f, "Vec3 dot product");
  test::checkVec3(cross({ 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }), { 0.0f, 0.0f, 1.0f },
    "Vec3 cross X x Y");
  test::checkVec3(cross({ 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }), { 1.0f, 0.0f, 0.0f },
    "Vec3 cross Y x Z");
  test::checkVec3(cross({ 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 0.0f }), { 0.0f, 1.0f, 0.0f },
    "Vec3 cross Z x X");
  test::checkNear(length({ 3.0f, 4.0f, 0.0f }), 5.0f, 1e-5f, "Vec3 length");
  test::checkVec3(normalize(Vec3{ 3.0f, 4.0f, 0.0f }), { 0.6f, 0.8f, 0.0f },
    "Vec3 normalize");
  test::checkVec3(normalize(Vec3{ 0.0f, 0.0f, 0.0f }), { 0.0f, 0.0f, 0.0f },
    "Vec3 normalize zero");

  const Vec4 a4{ 1.0f, 2.0f, 3.0f, 4.0f };
  const Vec4 b4{ 4.0f, 3.0f, 2.0f, 1.0f };
  test::checkVec4(a4 + b4, { 5.0f, 5.0f, 5.0f, 5.0f }, "Vec4 addition");
  test::checkVec4(a4 - b4, { -3.0f, -1.0f, 1.0f, 3.0f }, "Vec4 subtraction");
  test::checkVec4(-a4, { -1.0f, -2.0f, -3.0f, -4.0f }, "Vec4 negation");
  test::checkVec4(a4 * 2.0f, { 2.0f, 4.0f, 6.0f, 8.0f }, "Vec4 scalar multiply");
  test::checkVec4(a4 / 2.0f, { 0.5f, 1.0f, 1.5f, 2.0f }, "Vec4 scalar divide");
  Vec4 inPlace4 = a4;
  inPlace4 += b4;
  inPlace4 -= b4;
  inPlace4 *= 2.0f;
  test::checkVec4(inPlace4, { 2.0f, 4.0f, 6.0f, 8.0f }, "Vec4 in-place operators");

  const Quat identity{};
  test::checkNear(identity.x, 0.0f, 1e-6f, "identity quaternion x");
  test::checkNear(identity.y, 0.0f, 1e-6f, "identity quaternion y");
  test::checkNear(identity.z, 0.0f, 1e-6f, "identity quaternion z");
  test::checkNear(identity.w, 1.0f, 1e-6f, "identity quaternion w");
  test::checkVec3(rotate(identity, { 1.0f, 2.0f, 3.0f }), { 1.0f, 2.0f, 3.0f },
    "identity quaternion leaves a vector unchanged");

  const Quat z90 = Quat::fromAxisAngle({ 0.0f, 0.0f, 1.0f }, PI * 0.5f);
  test::checkVec3(rotate(z90, { 1.0f, 0.0f, 0.0f }), { 0.0f, 1.0f, 0.0f },
    "90 degrees about Z maps +X to +Y");
  test::checkVec3(rotate(z90, { 0.0f, 1.0f, 0.0f }), { -1.0f, 0.0f, 0.0f },
    "90 degrees about Z maps +Y to -X");

  const Quat y90 = Quat::fromAxisAngle({ 0.0f, 1.0f, 0.0f }, PI * 0.5f);
  test::checkVec3(rotate(y90, { 0.0f, 0.0f, 1.0f }), { 1.0f, 0.0f, 0.0f },
    "90 degrees about Y maps +Z to +X");
  test::checkVec3(rotate(y90, { 1.0f, 0.0f, 0.0f }), { 0.0f, 0.0f, -1.0f },
    "90 degrees about Y maps +X to -Z");

  const Quat zeroAxis = Quat::fromAxisAngle({ 0.0f, 0.0f, 0.0f }, PI * 0.5f);
  test::checkVec3(rotate(zeroAxis, { 1.0f, 2.0f, 3.0f }), { 1.0f, 2.0f, 3.0f },
    "axis-angle with a zero axis is identity");

  const Quat scaledAxis = Quat::fromAxisAngle({ 0.0f, 0.0f, 5.0f }, PI * 0.5f);
  test::checkVec3(rotate(scaledAxis, { 1.0f, 0.0f, 0.0f }), { 0.0f, 1.0f, 0.0f },
    "axis-angle normalizes its axis");

  const Quat doubled{ z90.x * 2.0f, z90.y * 2.0f, z90.z * 2.0f, z90.w * 2.0f };
  const Quat normalizedQuat = normalize(doubled);
  test::checkVec3(rotate(normalizedQuat, { 1.0f, 0.0f, 0.0f }), { 0.0f, 1.0f, 0.0f },
    "normalize keeps the rotation");
  test::checkVec3(rotate(normalize(Quat{ 0.0f, 0.0f, 0.0f, 0.0f }), { 1.0f, 2.0f, 3.0f }),
    { 1.0f, 2.0f, 3.0f }, "normalize of a zero quaternion is identity");

  const Vec3 original{ 1.0f, 2.0f, 3.0f };
  test::checkVec3(
    rotate(conjugate(z90), rotate(z90, original)),
    original,
    "conjugate inverts the rotation"
  );

  const Quat x90 = Quat::fromAxisAngle({ 1.0f, 0.0f, 0.0f }, PI * 0.5f);
  test::checkVec3(
    rotate(z90 * x90, { 1.0f, 0.0f, 0.0f }),
    rotate(z90, rotate(x90, { 1.0f, 0.0f, 0.0f })),
    "quaternion multiplication composes rotations"
  );

  // fromEuler applies roll (X), then pitch (Y), then yaw (Z): q = qZ * qY * qX.
  const Quat euler = Quat::fromEuler({ PI * 0.5f, 0.0f, PI * 0.5f });
  test::checkVec3(rotate(euler, { 1.0f, 0.0f, 0.0f }), { 0.0f, 1.0f, 0.0f },
    "Euler order: roll then yaw maps +X to +Y");
  test::checkVec3(rotate(euler, { 0.0f, 1.0f, 0.0f }), { 0.0f, 0.0f, 1.0f },
    "Euler order: roll maps +Y to +Z, yaw leaves it");

  const Quat source = Quat::fromEuler({ 0.3f, -0.4f, 0.5f });
  const Quat recovered = Quat::fromRotationMatrix(Mat4::rotation(source));
  test::checkVec3(rotate(recovered, { 1.0f, 0.0f, 0.0f }),
    rotate(source, { 1.0f, 0.0f, 0.0f }), "fromRotationMatrix round-trip X");
  test::checkVec3(rotate(recovered, { 0.0f, 1.0f, 0.0f }),
    rotate(source, { 0.0f, 1.0f, 0.0f }), "fromRotationMatrix round-trip Y");
  test::checkVec3(rotate(recovered, { 0.0f, 0.0f, 1.0f }),
    rotate(source, { 0.0f, 0.0f, 1.0f }), "fromRotationMatrix round-trip Z");
  const Quat recoveredIdentity = Quat::fromRotationMatrix(Mat4{});
  test::checkVec3(rotate(recoveredIdentity, { 1.0f, 2.0f, 3.0f }), { 1.0f, 2.0f, 3.0f },
    "fromRotationMatrix of identity");

  const Mat4 identityMatrix{};
  test::checkVec3(transformPoint(identityMatrix, { 1.0f, 2.0f, 3.0f }),
    { 1.0f, 2.0f, 3.0f }, "identity Mat4 point");
  test::checkVec3(transformDirection(identityMatrix, { 1.0f, 2.0f, 3.0f }),
    { 1.0f, 2.0f, 3.0f }, "identity Mat4 direction");

  const Mat4 translation = Mat4::translation({ 10.0f, -5.0f, 2.0f });
  test::checkVec3(transformPoint(translation, { 1.0f, 2.0f, 3.0f }),
    { 11.0f, -3.0f, 5.0f }, "translation moves points");
  test::checkVec3(transformDirection(translation, { 1.0f, 2.0f, 3.0f }),
    { 1.0f, 2.0f, 3.0f }, "translation leaves directions unchanged");

  const Mat4 scaling = Mat4::scaling({ 2.0f, 3.0f, 4.0f });
  test::checkVec3(transformPoint(scaling, { 1.0f, 2.0f, 3.0f }),
    { 2.0f, 6.0f, 12.0f }, "scaling scales points");
  test::checkVec3(transformDirection(scaling, { 1.0f, 2.0f, 3.0f }),
    { 2.0f, 6.0f, 12.0f }, "scaling scales directions");

  test::checkVec3(
    transformPoint(Mat4::rotation(z90), { 1.0f, 0.0f, 0.0f }),
    { 0.0f, 1.0f, 0.0f },
    "rotation matrix rotates a point"
  );

  const Mat4 combined = Mat4::translation({ 10.0f, 0.0f, 0.0f }) * Mat4::rotation(z90);
  test::checkVec3(transformPoint(combined, { 1.0f, 0.0f, 0.0f }),
    { 10.0f, 1.0f, 0.0f }, "matrix composition applies rotation before translation");
  test::checkVec4(combined * Vec4{ 1.0f, 0.0f, 0.0f, 1.0f },
    { 10.0f, 1.0f, 0.0f, 1.0f }, "Mat4 * Vec4");
  test::checkMat4(identityMatrix * identityMatrix, identityMatrix, "identity matrix product");

  const Mat4 projection = Mat4::perspective(PI * 0.5f, 2.0f, 1.0f, 10.0f);
  test::checkNear(projection.elements[0], 0.5f, 1e-4f, "perspective X scale");
  test::checkNear(projection.elements[5], 1.0f, 1e-4f, "perspective Y scale");
  test::checkNear(projection.elements[11], -1.0f, 1e-4f, "perspective W row");
  const Vec4 nearClip = projection * Vec4{ 0.0f, 0.0f, -1.0f, 1.0f };
  test::checkNear(nearClip.z / nearClip.w, -1.0f, 1e-4f, "near plane maps to NDC -1");
  const Vec4 farClip = projection * Vec4{ 0.0f, 0.0f, -10.0f, 1.0f };
  test::checkNear(farClip.z / farClip.w, 1.0f, 1e-4f, "far plane maps to NDC +1");
  const Vec4 rightClip = projection * Vec4{ 2.0f, 0.0f, -1.0f, 1.0f };
  test::checkNear(rightClip.x / rightClip.w, 1.0f, 1e-4f, "right edge maps to NDC +1");

  const Mat4 lookAt = Mat4::lookAt(
    { 0.0f, -5.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f }
  );
  test::checkVec3(transformPoint(lookAt, { 0.0f, 0.0f, 0.0f }),
    { 0.0f, 0.0f, -5.0f }, "lookAt puts the target in front of the camera");
  test::checkVec3(transformPoint(lookAt, { 1.0f, 0.0f, 0.0f }),
    { 1.0f, 0.0f, -5.0f }, "lookAt maps world +X to view +X");
  test::checkVec3(transformPoint(lookAt, { 0.0f, 0.0f, 1.0f }),
    { 0.0f, 1.0f, -5.0f }, "lookAt maps world +Z to view +Y");
  test::checkVec3(transformDirection(lookAt, { 0.0f, 1.0f, 0.0f }),
    { 0.0f, 0.0f, -1.0f }, "lookAt maps forward to view -Z");

  return test::finish("math");
}
