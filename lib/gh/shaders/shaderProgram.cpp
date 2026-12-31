#include <gh/shaders.hpp>

#include <map>
#include <string>
#include <vector>

#include <glad/glad.h>

#include <gh/exceptions.hpp>

using exc::shaders::ShaderCreationError;
using exc::shaders::ShaderProgramLinkingError;

ShaderProgram::ShaderProgram(std::map<ShaderType, std::vector<std::string>> sources)
{
  id = glCreateProgram();
  if (id == 0) {
    throw ShaderCreationError("Failed to create shader program");
  }

  try {
    std::map<ShaderType, Shader> shaders;
    for (auto& [type, paths] : sources) {
      auto it = shaders.emplace(type, Shader(type, paths)).first;
      it->second.compile();
      it->second.attach(id);
    }

    int success = GL_FALSE;
    glLinkProgram(id);
    glGetProgramiv(id, GL_LINK_STATUS, &success);
    if (!success) {
      int logLength = 0;
      glGetProgramiv(id, GL_INFO_LOG_LENGTH, &logLength);
      std::string infoLog(logLength > 0 ? static_cast<std::size_t>(logLength) : 1, '\0');
      if (logLength > 0) {
        glGetProgramInfoLog(id, logLength, nullptr, infoLog.data());
      }
      throw ShaderProgramLinkingError("Failed to link shader program:\n" + infoLog);
    }
  } catch (...) {
    // The shaders' destructors detach them before stack unwinding reaches here.
    glDeleteProgram(id);
    id = 0;
    throw;
  }
}

void ShaderProgram::use() const
{
  glUseProgram(id);
}

GLint ShaderProgram::getAttributeLocation(const std::string& name) const
{
  return glGetAttribLocation(id, name.c_str());
}

GLint ShaderProgram::getUniformLocation(const std::string& name) const
{
  return glGetUniformLocation(id, name.c_str());
}

ShaderProgram::~ShaderProgram() noexcept
{
  if (id != 0) {
    glDeleteProgram(id);
    id = 0;
  }
}

ShaderProgram::ShaderProgram(ShaderProgram&& other) noexcept
{
  id = other.id;
  other.id = 0;
}

ShaderProgram& ShaderProgram::operator=(ShaderProgram&& other) noexcept
{
  if (this != &other) {
    if (id != 0) {
      glDeleteProgram(id);
    }
    id = other.id;
    other.id = 0;
  }
  return *this;
}
