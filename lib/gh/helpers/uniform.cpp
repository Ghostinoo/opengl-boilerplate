#include <gh/helpers/uniform.hpp>

#include <gh/exceptions.hpp>

Uniform::Uniform(const std::string& name, const ShaderProgram& shaderProgram)
{
  program = shaderProgram.getID();
  loc = shaderProgram.getUniformLocation(name);
  if (loc < 0) {
    throw exc::shaders::LocationNotFoundInProgramError(
      "Uniform '" + name + "' was not found in the linked shader program"
    );
  }
}

void Uniform::set(float value) const
{
  glProgramUniform1f(program, loc, value);
}

void Uniform::set(int value) const
{
  glProgramUniform1i(program, loc, value);
}

void Uniform::set(bool value) const
{
  glProgramUniform1i(program, loc, value ? 1 : 0);
}

void Uniform::set(const Vec2& value) const
{
  glProgramUniform2f(program, loc, value.x, value.y);
}

void Uniform::set(const Vec3& value) const
{
  glProgramUniform3f(program, loc, value.x, value.y, value.z);
}

void Uniform::set(const Vec4& value) const
{
  glProgramUniform4f(program, loc, value.x, value.y, value.z, value.w);
}

void Uniform::set(const Mat4& value) const
{
  glProgramUniformMatrix4fv(program, loc, 1, GL_FALSE, value.elements.data());
}
