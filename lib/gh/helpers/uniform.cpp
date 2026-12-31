#include <gh/helpers/uniform.hpp>

#include <gh/exceptions.hpp>

Uniform::Uniform(const std::string& name, const ShaderProgram& shaderProgram)
{
  loc = shaderProgram.getUniformLocation(name);
  if (loc < 0) {
    throw exc::shaders::LocationNotFoundInProgramError(
      "Uniform '" + name + "' was not found in the linked shader program"
    );
  }
}
