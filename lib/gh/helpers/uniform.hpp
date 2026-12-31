#pragma once

#include <string>

#include <glad/glad.h>

#include <gh/math.hpp>
#include <gh/shaders.hpp>

class Uniform
{
private:
  GLuint program = 0;
  GLint loc = -1;

public:
  Uniform(const std::string& name, const ShaderProgram& shaderProgram);

  void set(float value) const;
  void set(int value) const;
  void set(bool value) const;
  void set(const Vec2& value) const;
  void set(const Vec3& value) const;
  void set(const Vec4& value) const;
  void set(const Mat4& value) const;
};
