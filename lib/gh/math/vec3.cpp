#include <gh/math.hpp>

#include <cmath>

Vec3 operator+(const Vec3& a, const Vec3& b)
{
  return { a.x + b.x, a.y + b.y, a.z + b.z };
}

Vec3 operator-(const Vec3& a, const Vec3& b)
{
  return { a.x - b.x, a.y - b.y, a.z - b.z };
}

Vec3 operator-(const Vec3& value)
{
  return { -value.x, -value.y, -value.z };
}

Vec3 operator*(const Vec3& value, float scalar)
{
  return { value.x * scalar, value.y * scalar, value.z * scalar };
}

Vec3 operator*(float scalar, const Vec3& value)
{
  return value * scalar;
}

Vec3 operator/(const Vec3& value, float scalar)
{
  return { value.x / scalar, value.y / scalar, value.z / scalar };
}

Vec3& operator+=(Vec3& lhs, const Vec3& rhs)
{
  lhs.x += rhs.x;
  lhs.y += rhs.y;
  lhs.z += rhs.z;
  return lhs;
}

Vec3& operator-=(Vec3& lhs, const Vec3& rhs)
{
  lhs.x -= rhs.x;
  lhs.y -= rhs.y;
  lhs.z -= rhs.z;
  return lhs;
}

Vec3& operator*=(Vec3& lhs, float scalar)
{
  lhs.x *= scalar;
  lhs.y *= scalar;
  lhs.z *= scalar;
  return lhs;
}

float dot(const Vec3& a, const Vec3& b)
{
  return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 cross(const Vec3& a, const Vec3& b)
{
  return {
    a.y * b.z - a.z * b.y,
    a.z * b.x - a.x * b.z,
    a.x * b.y - a.y * b.x
  };
}

float length(const Vec3& value)
{
  return std::sqrt(dot(value, value));
}

Vec3 normalize(const Vec3& value)
{
  const float len = length(value);
  if (len == 0.0f) {
    return {};
  }
  return value / len;
}
