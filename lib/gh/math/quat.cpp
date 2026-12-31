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
