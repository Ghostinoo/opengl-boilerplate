#include <gh/shaders.hpp>

#include <fstream>
#include <iterator>
#include <string>
#include <utility>

#include <glad/glad.h>

#include <gh/exceptions.hpp>

using exc::shaders::ShaderCompilationError;
using exc::shaders::ShaderCreationError;

namespace
{

std::string shaderInfoLog(GLuint shaderID)
{
  int logLength = 0;
  glGetShaderiv(shaderID, GL_INFO_LOG_LENGTH, &logLength);
  if (logLength <= 0) {
    return {};
  }
  std::string log(static_cast<std::size_t>(logLength), '\0');
  glGetShaderInfoLog(shaderID, logLength, nullptr, log.data());
  return log;
}

} // namespace

Shader::Shader(ShaderType shaderType, const std::vector<std::string>& toBeCompiledPaths)
{
  type = shaderType;
  if (toBeCompiledPaths.empty()) {
    throw ShaderCreationError("No shader source files were provided");
  }

  id = glCreateShader(static_cast<GLenum>(type));
  if (id == 0) {
    throw ShaderCreationError("Failed to create shader.");
  }

  sources.reserve(toBeCompiledPaths.size());
  for (const auto& path : toBeCompiledPaths) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
      glDeleteShader(id);
      id = 0;
      throw ShaderCreationError("Failed to open shader file: " + path);
    }

    std::string content{
      std::istreambuf_iterator<char>(file),
      std::istreambuf_iterator<char>()
    };
    if (file.bad()) {
      glDeleteShader(id);
      id = 0;
      throw ShaderCreationError("Failed while reading shader file: " + path);
    }

    sources.emplace_back(std::move(content));
  }

  // Build the pointer list only after every source is stored, so vector growth
  // can never invalidate the pointers handed to glShaderSource.
  std::vector<const char*> ptrs;
  ptrs.reserve(sources.size());
  for (const auto& source : sources) {
    ptrs.push_back(source.c_str());
  }

  glShaderSource(id, static_cast<GLsizei>(ptrs.size()), ptrs.data(), nullptr);
}

Shader::Shader(ShaderType shaderType, const std::string& path)
  : Shader(shaderType, std::vector<std::string>{path})
{
}

void Shader::attach(GLuint programID)
{
  if (id == 0) {
    throw ShaderCreationError("Cannot attach an uninitialized shader");
  }
  if (!compiled) {
    throw ShaderCompilationError("Cannot attach a shader that has not been compiled");
  }
  glAttachShader(programID, id);
  attachedTo = programID;
}

Shader::Shader(Shader&& other) noexcept
{
  id = other.id;
  compiled = other.compiled;
  attachedTo = other.attachedTo;
  type = other.type;
  sources = std::move(other.sources);

  other.id = 0;
  other.compiled = false;
  other.attachedTo = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept
{
  if (this != &other) {
    if (id != 0) {
      if (attachedTo != 0) {
        glDetachShader(attachedTo, id);
      }
      glDeleteShader(id);
    }

    id = other.id;
    compiled = other.compiled;
    attachedTo = other.attachedTo;
    type = other.type;
    sources = std::move(other.sources);

    other.id = 0;
    other.compiled = false;
    other.attachedTo = 0;
  }
  return *this;
}

void Shader::compile()
{
  if (id == 0) {
    throw ShaderCreationError("Cannot compile an uninitialized shader");
  }

  int success = GL_FALSE;
  glCompileShader(id);
  glGetShaderiv(id, GL_COMPILE_STATUS, &success);

  if (!success) {
    throw ShaderCompilationError("Failed to compile shader:\n" + shaderInfoLog(id));
  }

  compiled = true;
}

Shader::~Shader() noexcept
{
  if (id == 0) {
    return;
  }
  if (attachedTo != 0) {
    glDetachShader(attachedTo, id);
  }
  glDeleteShader(id);
}
