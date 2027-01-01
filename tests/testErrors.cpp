#include <stdexcept>
#include <string>

#include "testSupport.hpp"

#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>
#include <gh/scene.hpp>
#include <gh/textures.hpp>

namespace
{

template <typename Error>
void checkExceptionCode(exc::base::AppErrorCode expected, const char* description)
{
  const Error error("test message");
  test::check(error.getCode() == expected, description);
  test::check(std::string(error.what()) == "test message", description);
}

template <typename Error, typename Function>
void expectErrorCode(
  exc::base::AppErrorCode expected,
  Function&& function,
  const char* description
)
{
  try {
    function();
    test::check(false, description);
  } catch (const Error& error) {
    test::check(error.getCode() == expected, description);
  } catch (...) {
    test::check(false, description);
  }
}

} // namespace

int main()
{
  checkExceptionCode<exc::gl::GLFWInitializationError>(
    exc::base::GLFW_INITIALIZATION_FAILED, "GLFWInitializationError code");
  checkExceptionCode<exc::gl::GLFWNotInitialized>(
    exc::base::GLFW_ISNT_INITIALIZED, "GLFWNotInitialized code");
  checkExceptionCode<exc::gl::InvalidWindowArgumentError>(
    exc::base::INVALID_WINDOW_ARGUMENT, "InvalidWindowArgumentError code");
  checkExceptionCode<exc::gl::GLADInitializationError>(
    exc::base::GLAD_INITIALIZATION_FAILED, "GLADInitializationError code");

  checkExceptionCode<exc::buffers::BufferTypeNotSupported>(
    exc::base::BUFFER_TYPE_NOT_SUPPORTED, "BufferTypeNotSupported code");
  checkExceptionCode<exc::buffers::InvalidVertexAttribute>(
    exc::base::INVALID_VERTEX_ATTRIBUTE, "InvalidVertexAttribute code");
  checkExceptionCode<exc::buffers::BufferUpdateError>(
    exc::base::BUFFER_UPDATE_ERROR, "BufferUpdateError code");

  checkExceptionCode<exc::shaders::ShaderCreationError>(
    exc::base::SHADER_CREATION_ERROR, "ShaderCreationError code");
  checkExceptionCode<exc::shaders::ShaderCompilationError>(
    exc::base::SHADER_COMPILATION_ERROR, "ShaderCompilationError code");
  checkExceptionCode<exc::shaders::ShaderProgramLinkingError>(
    exc::base::SHADER_PROGRAM_LINKING_ERROR, "ShaderProgramLinkingError code");
  checkExceptionCode<exc::shaders::LocationNotFoundInProgramError>(
    exc::base::LOCATION_NOT_FOUND_IN_PROGRAM, "LocationNotFoundInProgramError code");

  checkExceptionCode<exc::textures::TextureCreationError>(
    exc::base::TEXTURE_CREATION_ERROR, "TextureCreationError code");
  checkExceptionCode<exc::textures::TextureUpdateError>(
    exc::base::TEXTURE_UPDATE_ERROR, "TextureUpdateError code");

  checkExceptionCode<exc::scene::InvalidSceneArgumentError>(
    exc::base::INVALID_SCENE_ARGUMENT, "InvalidSceneArgumentError code");
  checkExceptionCode<exc::scene::MeshLoadError>(
    exc::base::MESH_LOAD_ERROR, "MeshLoadError code");

  bool caughtByAppError = false;
  try {
    loadObjMesh("tests/assets/missing.obj");
  } catch (const exc::base::AppError& error) {
    caughtByAppError = true;
    const std::string message = error.what();
    test::check(error.getCode() == exc::base::MESH_LOAD_ERROR,
      "missing OBJ reports MESH_LOAD_ERROR");
    test::check(message.find("missing.obj") != std::string::npos,
      "mesh error message names the file");
    const char* sourceFile = error.getLocation().file_name();
    test::check(sourceFile != nullptr && sourceFile[0] != '\0',
      "AppError records its source file");
    test::check(error.getLocation().line() > 0, "AppError records its source line");
    const std::string info = error.fullInfo();
    test::check(info.find(message) != std::string::npos, "fullInfo contains what()");
    test::check(info.find(sourceFile) != std::string::npos,
      "fullInfo contains the source file");
    test::check(info.find(":") != std::string::npos, "fullInfo contains the line separator");
  }
  test::check(caughtByAppError, "missing OBJ throws an AppError");

  bool caughtAsRuntimeError = false;
  try {
    makeBoxMesh({ 0.0f, 1.0f, 1.0f });
  } catch (const std::runtime_error&) {
    caughtAsRuntimeError = true;
  }
  test::check(caughtAsRuntimeError, "AppError derives from std::runtime_error");

  expectErrorCode<exc::scene::InvalidSceneArgumentError>(
    exc::base::INVALID_SCENE_ARGUMENT,
    [] { makeBoxMesh({ 0.0f, 1.0f, 1.0f }); },
    "invalid box size throws InvalidSceneArgumentError");
  expectErrorCode<exc::scene::MeshLoadError>(
    exc::base::MESH_LOAD_ERROR,
    [] { loadObjMesh("tests/assets/missing.obj"); },
    "missing OBJ throws MeshLoadError");
  expectErrorCode<exc::textures::TextureCreationError>(
    exc::base::TEXTURE_CREATION_ERROR,
    [] { Texture texture(0, 4); },
    "zero texture width throws TextureCreationError");
  expectErrorCode<exc::textures::TextureCreationError>(
    exc::base::TEXTURE_CREATION_ERROR,
    [] { Texture texture(4, 4, static_cast<TextureFormat>(0)); },
    "unsupported texture format throws TextureCreationError");
  expectErrorCode<exc::gl::InvalidWindowArgumentError>(
    exc::base::INVALID_WINDOW_ARGUMENT,
    [] { managers::Window window(0, 100, "invalid"); },
    "zero window width throws InvalidWindowArgumentError");
  expectErrorCode<exc::gl::InvalidWindowArgumentError>(
    exc::base::INVALID_WINDOW_ARGUMENT,
    [] { managers::Window window(100, 100, nullptr); },
    "null window name throws InvalidWindowArgumentError");

  return test::finish("errors");
}
