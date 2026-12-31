#pragma once

#include <map>
#include <string>
#include <vector>

#include <glad/glad.h>

enum class ShaderType
{
  Vertex = GL_VERTEX_SHADER,
  Fragment = GL_FRAGMENT_SHADER,
  Compute = GL_COMPUTE_SHADER,
  TessControl = GL_TESS_CONTROL_SHADER,
  TessEvaluation = GL_TESS_EVALUATION_SHADER,
  Geometry = GL_GEOMETRY_SHADER
};

class Shader
{
private:
  GLuint id = 0;
  bool compiled = false;
  GLuint attachedTo = 0;
  ShaderType type = ShaderType(0);
  std::vector<std::string> sources;

public:
  Shader() = default;
  Shader(ShaderType shaderType, const std::vector<std::string>& toBeCompiledPaths);
  Shader(ShaderType shaderType, const std::string& path);
  ~Shader() noexcept;

  Shader(const Shader&) = delete;
  Shader& operator=(const Shader&) = delete;
  Shader(Shader&&) noexcept;
  Shader& operator=(Shader&&) noexcept;

  GLuint getID() const noexcept
  {
    return id;
  }

  void compile();
  void attach(GLuint programID);
};

class ShaderProgram
{
private:
  GLuint id = 0;

public:
  ShaderProgram(std::map<ShaderType, std::vector<std::string>> sources);
  ~ShaderProgram() noexcept;

  ShaderProgram(const ShaderProgram&) = delete;
  ShaderProgram& operator=(const ShaderProgram&) = delete;
  ShaderProgram(ShaderProgram&&) noexcept;
  ShaderProgram& operator=(ShaderProgram&&) noexcept;

  void use() const;

  GLuint getID() const noexcept
  {
    return id;
  }

  GLint getAttributeLocation(const std::string& name) const;
  GLint getUniformLocation(const std::string& name) const;
};
