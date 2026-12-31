#pragma once

#include <source_location>
#include <string>

#include <gh/exceptions/base.hpp>

namespace exc::scene
{

class InvalidSceneArgumentError : public base::AppError
{
public:
  explicit InvalidSceneArgumentError(
    const std::string& message,
    std::source_location loc = std::source_location::current()
  ) : base::AppError(message, base::INVALID_SCENE_ARGUMENT, loc)
  {
  }
};

class MeshLoadError : public base::AppError
{
public:
  explicit MeshLoadError(
    const std::string& message,
    std::source_location loc = std::source_location::current()
  ) : base::AppError(message, base::MESH_LOAD_ERROR, loc)
  {
  }
};

} // namespace exc::scene
