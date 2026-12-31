#pragma once

#include <array>

struct Vec2
{
  float x = 0.0f;
  float y = 0.0f;
};

Vec2 operator+(const Vec2& a, const Vec2& b);
Vec2 operator-(const Vec2& a, const Vec2& b);
Vec2 operator-(const Vec2& value);
Vec2 operator*(const Vec2& value, float scalar);
Vec2 operator*(float scalar, const Vec2& value);
Vec2 operator/(const Vec2& value, float scalar);
Vec2& operator+=(Vec2& lhs, const Vec2& rhs);
Vec2& operator-=(Vec2& lhs, const Vec2& rhs);
Vec2& operator*=(Vec2& lhs, float scalar);

struct Vec3
{
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
};

Vec3 operator+(const Vec3& a, const Vec3& b);
Vec3 operator-(const Vec3& a, const Vec3& b);
Vec3 operator-(const Vec3& value);
Vec3 operator*(const Vec3& value, float scalar);
Vec3 operator*(float scalar, const Vec3& value);
Vec3 operator/(const Vec3& value, float scalar);
Vec3& operator+=(Vec3& lhs, const Vec3& rhs);
Vec3& operator-=(Vec3& lhs, const Vec3& rhs);
Vec3& operator*=(Vec3& lhs, float scalar);

float dot(const Vec3& a, const Vec3& b);
Vec3 cross(const Vec3& a, const Vec3& b);
float length(const Vec3& value);
Vec3 normalize(const Vec3& value);

struct Vec4
{
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float w = 0.0f;
};

Vec4 operator+(const Vec4& a, const Vec4& b);
Vec4 operator-(const Vec4& a, const Vec4& b);
Vec4 operator-(const Vec4& value);
Vec4 operator*(const Vec4& value, float scalar);
Vec4 operator*(float scalar, const Vec4& value);
Vec4 operator/(const Vec4& value, float scalar);
Vec4& operator+=(Vec4& lhs, const Vec4& rhs);
Vec4& operator-=(Vec4& lhs, const Vec4& rhs);
Vec4& operator*=(Vec4& lhs, float scalar);

struct Mat4;

struct Quat
{
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float w = 1.0f;

  // Euler order: roll about X, pitch about Y, yaw about Z, all in radians.
  static Quat fromAxisAngle(const Vec3& axis, float radians);
  static Quat fromEuler(const Vec3& eulerRadians);
  static Quat fromRotationMatrix(const Mat4& matrix);
};

Quat operator*(const Quat& a, const Quat& b);
Quat normalize(const Quat& value);
Quat conjugate(const Quat& value);
Vec3 rotate(const Quat& rotation, const Vec3& value);

struct Mat4
{
  // Column-major: elements[column * 4 + row]. Default-constructed is identity.
  std::array<float, 16> elements = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
  };

  static Mat4 translation(const Vec3& offset);
  static Mat4 scaling(const Vec3& factors);
  static Mat4 rotation(const Quat& rotation);
  static Mat4 perspective(float fovY, float aspect, float nearPlane, float farPlane);
  static Mat4 lookAt(const Vec3& eye, const Vec3& target, const Vec3& up);
};

Mat4 operator*(const Mat4& a, const Mat4& b);
Vec4 operator*(const Mat4& matrix, const Vec4& value);
Vec3 transformPoint(const Mat4& matrix, const Vec3& point);
Vec3 transformDirection(const Mat4& matrix, const Vec3& direction);
