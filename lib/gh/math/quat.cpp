#include <gh/math.hpp>

#include <cmath>

Quat operator*(const Quat& a, const Quat& b)
{
  const Vec3 vectorA{ a.x, a.y, a.z };
  const Vec3 vectorB{ b.x, b.y, b.z };
  const Vec3 vector = vectorA * b.w + vectorB * a.w + cross(vectorA, vectorB);
  return {
    vector.x,
    vector.y,
    vector.z,
    a.w * b.w - dot(vectorA, vectorB)
  };
}

Quat normalize(const Quat& value)
{
  const float len = std::sqrt(
    value.x * value.x + value.y * value.y + value.z * value.z + value.w * value.w
  );
  if (len == 0.0f) {
    return {};
  }
  return { value.x / len, value.y / len, value.z / len, value.w / len };
}

Quat conjugate(const Quat& value)
{
  return { -value.x, -value.y, -value.z, value.w };
}

Vec3 rotate(const Quat& rotation, const Vec3& value)
{
  const Vec3 q{ rotation.x, rotation.y, rotation.z };
  const Vec3 t = cross(q, value) * 2.0f;
  return value + t * rotation.w + cross(q, t);
}

Quat Quat::fromAxisAngle(const Vec3& axis, float radians)
{
  const Vec3 unitAxis = normalize(axis);
  if (unitAxis.x == 0.0f && unitAxis.y == 0.0f && unitAxis.z == 0.0f) {
    return {};
  }
  const float halfAngle = radians * 0.5f;
  const float sine = std::sin(halfAngle);
  return {
    unitAxis.x * sine,
    unitAxis.y * sine,
    unitAxis.z * sine,
    std::cos(halfAngle)
  };
}

Quat Quat::fromEuler(const Vec3& eulerRadians)
{
  const Quat roll = Quat::fromAxisAngle({ 1.0f, 0.0f, 0.0f }, eulerRadians.x);
  const Quat pitch = Quat::fromAxisAngle({ 0.0f, 1.0f, 0.0f }, eulerRadians.y);
  const Quat yaw = Quat::fromAxisAngle({ 0.0f, 0.0f, 1.0f }, eulerRadians.z);
  return yaw * pitch * roll;
}

Quat Quat::fromRotationMatrix(const Mat4& matrix)
{
  const float m00 = matrix.elements[0];
  const float m10 = matrix.elements[1];
  const float m20 = matrix.elements[2];
  const float m01 = matrix.elements[4];
  const float m11 = matrix.elements[5];
  const float m21 = matrix.elements[6];
  const float m02 = matrix.elements[8];
  const float m12 = matrix.elements[9];
  const float m22 = matrix.elements[10];
  const float trace = m00 + m11 + m22;

  Quat result;
  if (trace > 0.0f) {
    const float s = std::sqrt(trace + 1.0f) * 2.0f;
    result.w = 0.25f * s;
    result.x = (m21 - m12) / s;
    result.y = (m02 - m20) / s;
    result.z = (m10 - m01) / s;
  } else if (m00 > m11 && m00 > m22) {
    const float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
    result.w = (m21 - m12) / s;
    result.x = 0.25f * s;
    result.y = (m01 + m10) / s;
    result.z = (m02 + m20) / s;
  } else if (m11 > m22) {
    const float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
    result.w = (m02 - m20) / s;
    result.x = (m01 + m10) / s;
    result.y = 0.25f * s;
    result.z = (m12 + m21) / s;
  } else {
    const float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
    result.w = (m10 - m01) / s;
    result.x = (m02 + m20) / s;
    result.y = (m12 + m21) / s;
    result.z = 0.25f * s;
  }
  return normalize(result);
}
