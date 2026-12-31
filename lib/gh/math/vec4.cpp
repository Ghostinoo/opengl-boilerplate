#include <gh/math.hpp>

Vec4 operator+(const Vec4& a, const Vec4& b)
{
  return { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w };
}

Vec4 operator-(const Vec4& a, const Vec4& b)
{
  return { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w };
}

Vec4 operator-(const Vec4& value)
{
  return { -value.x, -value.y, -value.z, -value.w };
}

Vec4 operator*(const Vec4& value, float scalar)
{
  return { value.x * scalar, value.y * scalar, value.z * scalar, value.w * scalar };
}

Vec4 operator*(float scalar, const Vec4& value)
{
  return value * scalar;
}

Vec4 operator/(const Vec4& value, float scalar)
{
  return { value.x / scalar, value.y / scalar, value.z / scalar, value.w / scalar };
}

Vec4& operator+=(Vec4& lhs, const Vec4& rhs)
{
  lhs.x += rhs.x;
  lhs.y += rhs.y;
  lhs.z += rhs.z;
  lhs.w += rhs.w;
  return lhs;
}

Vec4& operator-=(Vec4& lhs, const Vec4& rhs)
{
  lhs.x -= rhs.x;
  lhs.y -= rhs.y;
  lhs.z -= rhs.z;
  lhs.w -= rhs.w;
  return lhs;
}

Vec4& operator*=(Vec4& lhs, float scalar)
{
  lhs.x *= scalar;
  lhs.y *= scalar;
  lhs.z *= scalar;
  lhs.w *= scalar;
  return lhs;
}
