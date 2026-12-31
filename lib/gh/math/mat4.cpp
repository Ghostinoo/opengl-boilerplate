#include <gh/math.hpp>

#include <cmath>

Mat4 operator*(const Mat4& a, const Mat4& b)
{
  Mat4 result{};
  for (int column = 0; column < 4; ++column) {
    for (int row = 0; row < 4; ++row) {
      float sum = 0.0f;
      for (int k = 0; k < 4; ++k) {
        sum += a.elements[k * 4 + row] * b.elements[column * 4 + k];
      }
      result.elements[column * 4 + row] = sum;
    }
  }
  return result;
}

Vec4 operator*(const Mat4& matrix, const Vec4& value)
{
  return {
    matrix.elements[0] * value.x + matrix.elements[4] * value.y
      + matrix.elements[8] * value.z + matrix.elements[12] * value.w,
    matrix.elements[1] * value.x + matrix.elements[5] * value.y
      + matrix.elements[9] * value.z + matrix.elements[13] * value.w,
    matrix.elements[2] * value.x + matrix.elements[6] * value.y
      + matrix.elements[10] * value.z + matrix.elements[14] * value.w,
    matrix.elements[3] * value.x + matrix.elements[7] * value.y
      + matrix.elements[11] * value.z + matrix.elements[15] * value.w
  };
}

Vec3 transformPoint(const Mat4& matrix, const Vec3& point)
{
  const Vec4 value = matrix * Vec4{ point.x, point.y, point.z, 1.0f };
  return { value.x, value.y, value.z };
}

Vec3 transformDirection(const Mat4& matrix, const Vec3& direction)
{
  const Vec4 value = matrix * Vec4{ direction.x, direction.y, direction.z, 0.0f };
  return { value.x, value.y, value.z };
}

Mat4 Mat4::translation(const Vec3& offset)
{
  Mat4 result{};
  result.elements[12] = offset.x;
  result.elements[13] = offset.y;
  result.elements[14] = offset.z;
  return result;
}

Mat4 Mat4::scaling(const Vec3& factors)
{
  Mat4 result{};
  result.elements[0] = factors.x;
  result.elements[5] = factors.y;
  result.elements[10] = factors.z;
  return result;
}

Mat4 Mat4::rotation(const Quat& rotation)
{
  const Quat q = normalize(rotation);
  const float xx = q.x * q.x;
  const float yy = q.y * q.y;
  const float zz = q.z * q.z;
  const float xy = q.x * q.y;
  const float xz = q.x * q.z;
  const float yz = q.y * q.z;
  const float wx = q.w * q.x;
  const float wy = q.w * q.y;
  const float wz = q.w * q.z;

  Mat4 result{};
  result.elements[0] = 1.0f - 2.0f * (yy + zz);
  result.elements[1] = 2.0f * (xy + wz);
  result.elements[2] = 2.0f * (xz - wy);
  result.elements[4] = 2.0f * (xy - wz);
  result.elements[5] = 1.0f - 2.0f * (xx + zz);
  result.elements[6] = 2.0f * (yz + wx);
  result.elements[8] = 2.0f * (xz + wy);
  result.elements[9] = 2.0f * (yz - wx);
  result.elements[10] = 1.0f - 2.0f * (xx + yy);
  return result;
}

Mat4 Mat4::perspective(float fovY, float aspect, float nearPlane, float farPlane)
{
  Mat4 result{};
  result.elements.fill(0.0f);
  const float focal = 1.0f / std::tan(fovY * 0.5f);
  result.elements[0] = focal / aspect;
  result.elements[5] = focal;
  result.elements[10] = (farPlane + nearPlane) / (nearPlane - farPlane);
  result.elements[11] = -1.0f;
  result.elements[14] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
  return result;
}

Mat4 Mat4::lookAt(const Vec3& eye, const Vec3& target, const Vec3& up)
{
  const Vec3 forward = normalize(target - eye);
  const Vec3 right = normalize(cross(forward, up));
  const Vec3 trueUp = cross(right, forward);

  Mat4 result{};
  result.elements[0] = right.x;
  result.elements[1] = trueUp.x;
  result.elements[2] = -forward.x;
  result.elements[4] = right.y;
  result.elements[5] = trueUp.y;
  result.elements[6] = -forward.y;
  result.elements[8] = right.z;
  result.elements[9] = trueUp.z;
  result.elements[10] = -forward.z;
  result.elements[12] = -dot(right, eye);
  result.elements[13] = -dot(trueUp, eye);
  result.elements[14] = dot(forward, eye);
  return result;
}
