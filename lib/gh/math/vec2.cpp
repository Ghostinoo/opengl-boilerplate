#include <gh/math.hpp>

Vec2 operator+(const Vec2& a, const Vec2& b)
{
  return { a.x + b.x, a.y + b.y };
}

Vec2 operator-(const Vec2& a, const Vec2& b)
{
  return { a.x - b.x, a.y - b.y };
}

Vec2 operator-(const Vec2& value)
{
  return { -value.x, -value.y };
}

Vec2 operator*(const Vec2& value, float scalar)
{
  return { value.x * scalar, value.y * scalar };
}

Vec2 operator*(float scalar, const Vec2& value)
{
  return value * scalar;
}

Vec2 operator/(const Vec2& value, float scalar)
{
  return { value.x / scalar, value.y / scalar };
}

Vec2& operator+=(Vec2& lhs, const Vec2& rhs)
{
  lhs.x += rhs.x;
  lhs.y += rhs.y;
  return lhs;
}

Vec2& operator-=(Vec2& lhs, const Vec2& rhs)
{
  lhs.x -= rhs.x;
  lhs.y -= rhs.y;
  return lhs;
}

Vec2& operator*=(Vec2& lhs, float scalar)
{
  lhs.x *= scalar;
  lhs.y *= scalar;
  return lhs;
}
