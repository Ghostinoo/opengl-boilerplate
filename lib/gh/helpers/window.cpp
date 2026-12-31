#include <gh/helpers/managers.hpp>

#include <gh/exceptions.hpp>

namespace
{

struct InputState
{
  double lastCursorX = 0.0;
  double lastCursorY = 0.0;
  bool hasCursor = false;
  Vec2 cursorDelta{};
  float scrollDelta = 0.0f;
  bool cursorCaptured = false;
};

InputState input;

GLFWwindow* requireWindow()
{
  if (!managers::window::window) {
    throw exc::gl::GLFWNotInitialized("Window manager is not initialized");
  }
  return managers::window::window;
}

void resetCursorTracking()
{
  input.hasCursor = false;
  input.cursorDelta = {};
}

void cursorPositionCallback(GLFWwindow*, double x, double y)
{
  if (!input.hasCursor) {
    input.lastCursorX = x;
    input.lastCursorY = y;
    input.hasCursor = true;
    return;
  }
  input.cursorDelta.x += static_cast<float>(x - input.lastCursorX);
  input.cursorDelta.y += static_cast<float>(y - input.lastCursorY);
  input.lastCursorX = x;
  input.lastCursorY = y;
}

void scrollCallback(GLFWwindow*, double, double yOffset)
{
  input.scrollDelta += static_cast<float>(yOffset);
}

void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
  glViewport(0, 0, width, height);
}

void escapeKey(GLFWwindow*, int key, int, int action, int)
{
  if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
    managers::window::close();
  }
}

} // namespace

void managers::window::init(
  unsigned int width,
  unsigned int height,
  const char* name,
  bool resizable
)
{
  if (window) {
    throw exc::gl::GLFWInitializationError("Window manager is already initialized");
  }
  if (!glfwInit()) {
    throw exc::gl::GLFWInitializationError("Failed to initialize GLFW");
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_RESIZABLE, resizable ? GL_TRUE : GL_FALSE);

  window = glfwCreateWindow(width, height, name, nullptr, nullptr);
  if (!window) {
    glfwTerminate();
    throw exc::gl::GLFWInitializationError("Failed to create GLFW window");
  }

  glfwMakeContextCurrent(window);

  if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
    destroy();
    throw exc::gl::GLADInitializationError("Failed to initialize GLAD");
  }

  int framebufferWidth = 0;
  int framebufferHeight = 0;
  glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
  glViewport(0, 0, framebufferWidth, framebufferHeight);

  input = InputState{};
  glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
  glfwSetCursorPosCallback(window, cursorPositionCallback);
  glfwSetScrollCallback(window, scrollCallback);
  registerInputCallback(escapeKey);
}

void managers::window::destroy()
{
  if (!window) {
    return;
  }
  glfwDestroyWindow(window);
  glfwTerminate();
  window = nullptr;
  input = InputState{};
}

bool managers::window::shouldClose()
{
  return glfwWindowShouldClose(requireWindow());
}

void managers::window::update()
{
  GLFWwindow* current = requireWindow();
  glfwSwapBuffers(current);
  glfwPollEvents();
}

void managers::window::close()
{
  if (!window) {
    return;
  }
  glfwSetWindowShouldClose(window, true);
}

void managers::window::registerInputCallback(
  void (*callback)(GLFWwindow* window, int key, int scancode, int action, int mods)
)
{
  glfwSetKeyCallback(requireWindow(), callback);
}

bool managers::window::isKeyDown(int key)
{
  return glfwGetKey(requireWindow(), key) == GLFW_PRESS;
}

bool managers::window::isMouseButtonDown(int button)
{
  return glfwGetMouseButton(requireWindow(), button) == GLFW_PRESS;
}

void managers::window::setCursorCaptured(bool captured)
{
  GLFWwindow* current = requireWindow();
  if (input.cursorCaptured == captured) {
    return;
  }
  glfwSetInputMode(
    current,
    GLFW_CURSOR,
    captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL
  );
  input.cursorCaptured = captured;
  input.scrollDelta = 0.0f;
  resetCursorTracking();
}

bool managers::window::isCursorCaptured()
{
  requireWindow();
  return input.cursorCaptured;
}

Vec2 managers::window::consumeCursorDelta()
{
  requireWindow();
  const Vec2 result = input.cursorDelta;
  input.cursorDelta = {};
  return result;
}

float managers::window::consumeScrollDelta()
{
  requireWindow();
  const float result = input.scrollDelta;
  input.scrollDelta = 0.0f;
  return result;
}
