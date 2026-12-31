#pragma once

#include <string>

#include <glad/glad.h>

#include <gh/shaders.hpp>

class Uniform
{
private:
  GLint loc = -1;

public:
  Uniform(const std::string& name, const ShaderProgram& shaderProgram);
};
