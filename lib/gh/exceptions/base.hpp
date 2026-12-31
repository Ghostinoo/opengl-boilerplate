#pragma once

#include <source_location>
#include <stdexcept>
#include <string>

namespace exc::base
{

enum AppErrorCode
{
  GLFW_INITIALIZATION_FAILED = 0x0000,
  GLFW_ISNT_INITIALIZED = 0x0001,
  INVALID_WINDOW_ARGUMENT = 0x0002,

  GLAD_INITIALIZATION_FAILED = 0x0100,

  BUFFER_TYPE_NOT_SUPPORTED = 0x0200,
  INVALID_VERTEX_ATTRIBUTE = 0x0201,
  BUFFER_UPDATE_ERROR = 0x0202,

  SHADER_CREATION_ERROR = 0x0300,
  SHADER_COMPILATION_ERROR = 0x0301,
  SHADER_PROGRAM_LINKING_ERROR = 0x0302,
  LOCATION_NOT_FOUND_IN_PROGRAM = 0x0303,

  TEXTURE_CREATION_ERROR = 0x0400,
  TEXTURE_UPDATE_ERROR = 0x0401,

  INVALID_SCENE_ARGUMENT = 0x0500,
  MESH_LOAD_ERROR = 0x0501
};

class AppError : public std::runtime_error
{
private:
  AppErrorCode code;
  std::source_location location;

public:
  explicit AppError(
    const std::string& message,
    AppErrorCode code,
    std::source_location loc = std::source_location::current()
  )
    : std::runtime_error(message), code(code), location(loc)
  {
  }

  const std::source_location& getLocation() const noexcept
  {
    return location;
  }

  AppErrorCode getCode() const noexcept
  {
    return code;
  }

  std::string fullInfo() const
  {
    return (
      std::string(what()) +
      " [" + location.file_name() +
      ":" + std::to_string(location.line()) + "]"
    );
  }
};

} // namespace exc::base
