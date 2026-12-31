#include <gh/helpers/managers.hpp>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <gh/exceptions.hpp>

namespace
{

bool activeWindow = false;
std::string lastGlfwError;

void glfwErrorCallback(int errorCode, const char* description)
{
  const std::string text =
    description != nullptr ? description : std::string("Unknown GLFW error");
  lastGlfwError = text + " (GLFW error " + std::to_string(errorCode) + ")";
  std::cerr << "GLFW error " << errorCode << ": " << text << '\n';
}

std::string glfwErrorSuffix()
{
  if (lastGlfwError.empty()) {
    return {};
  }
  return ": " + lastGlfwError;
}

#ifndef NDEBUG
const char* debugSeverityName(GLenum severity)
{
  switch (severity) {
    case GL_DEBUG_SEVERITY_HIGH:
      return "high";
    case GL_DEBUG_SEVERITY_MEDIUM:
      return "medium";
    case GL_DEBUG_SEVERITY_LOW:
      return "low";
    case GL_DEBUG_SEVERITY_NOTIFICATION:
      return "notification";
    default:
      return "unknown";
  }
}

void glDebugCallback(
  GLenum,
  GLenum,
  GLuint id,
  GLenum severity,
  GLsizei,
  const GLchar* message,
  const void*
)
{
  std::cerr << "OpenGL debug (" << debugSeverityName(severity) << ", id " << id
            << "): " << (message != nullptr ? message : "") << '\n';
}
#endif

} // namespace

managers::Window::Window(
  unsigned int width,
  unsigned int height,
  const char* name,
  bool resizable
)
{
  if (activeWindow) {
    throw exc::gl::GLFWInitializationError("A window already exists");
  }
  if (width == 0 || height == 0) {
    throw exc::gl::InvalidWindowArgumentError(
      "Window dimensions must be positive"
    );
  }
  if (name == nullptr) {
    throw exc::gl::InvalidWindowArgumentError("Window name must not be null");
  }

  activeWindow = true;
  glfwSetErrorCallback(glfwErrorCallback);
  lastGlfwError.clear();
  if (!glfwInit()) {
    activeWindow = false;
    throw exc::gl::GLFWInitializationError(
      "Failed to initialize GLFW" + glfwErrorSuffix()
    );
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_RESIZABLE, resizable ? GL_TRUE : GL_FALSE);
#ifndef NDEBUG
  glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif

  window = glfwCreateWindow(width, height, name, nullptr, nullptr);
  if (window == nullptr) {
    glfwTerminate();
    activeWindow = false;
    throw exc::gl::GLFWInitializationError(
      "Failed to create GLFW window" + glfwErrorSuffix()
    );
  }

  glfwMakeContextCurrent(window);
  if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
    glfwDestroyWindow(window);
    window = nullptr;
    glfwTerminate();
    activeWindow = false;
    throw exc::gl::GLADInitializationError("Failed to initialize GLAD");
  }

#ifndef NDEBUG
  if (glDebugMessageCallback != nullptr) {
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageControl(
      GL_DONT_CARE,
      GL_DONT_CARE,
      GL_DONT_CARE,
      0,
      nullptr,
      GL_TRUE
    );
    glDebugMessageControl(
      GL_DONT_CARE,
      GL_DONT_CARE,
      GL_DEBUG_SEVERITY_NOTIFICATION,
      0,
      nullptr,
      GL_FALSE
    );
    glDebugMessageCallback(glDebugCallback, nullptr);
  }
#endif

  glfwSetWindowUserPointer(window, this);
  glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
  glfwSetCursorPosCallback(window, cursorPositionCallback);
  glfwSetScrollCallback(window, scrollCallback);
  glfwSetKeyCallback(window, keyCallback);

  int framebufferWidth = 0;
  int framebufferHeight = 0;
  glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
  glViewport(0, 0, framebufferWidth, framebufferHeight);

  glfwSwapInterval(1);
  vsync = true;
}

managers::Window::~Window() noexcept
{
  if (window == nullptr) {
    return;
  }
  glfwDestroyWindow(window);
  window = nullptr;
  glfwTerminate();
  activeWindow = false;
}

managers::Window::Window(Window&& other) noexcept
  : window(other.window),
    lastCursorX(other.lastCursorX),
    lastCursorY(other.lastCursorY),
    hasCursor(other.hasCursor),
    cursorDelta(other.cursorDelta),
    scrollDelta(other.scrollDelta),
    cursorCaptured(other.cursorCaptured),
    vsync(other.vsync),
    keyCallbacks(std::move(other.keyCallbacks)),
    nextCallbackId(other.nextCallbackId)
{
  other.window = nullptr;
  other.resetInput();
  other.keyCallbacks.clear();
  other.nextCallbackId = 0;
  if (window != nullptr) {
    glfwSetWindowUserPointer(window, this);
  }
}

managers::Window& managers::Window::operator=(Window&& other) noexcept
{
  if (this != &other) {
    if (window != nullptr) {
      glfwDestroyWindow(window);
      glfwTerminate();
      activeWindow = false;
    }
    window = other.window;
    lastCursorX = other.lastCursorX;
    lastCursorY = other.lastCursorY;
    hasCursor = other.hasCursor;
    cursorDelta = other.cursorDelta;
    scrollDelta = other.scrollDelta;
    cursorCaptured = other.cursorCaptured;
    vsync = other.vsync;
    keyCallbacks = std::move(other.keyCallbacks);
    nextCallbackId = other.nextCallbackId;

    other.window = nullptr;
    other.resetInput();
    other.keyCallbacks.clear();
    other.nextCallbackId = 0;
    if (window != nullptr) {
      glfwSetWindowUserPointer(window, this);
      activeWindow = true;
    }
  }
  return *this;
}

GLFWwindow* managers::Window::requireWindow() const
{
  if (window == nullptr) {
    throw exc::gl::GLFWNotInitialized("Window is not initialized");
  }
  return window;
}

void managers::Window::resetCursorTracking()
{
  hasCursor = false;
  cursorDelta = {};
}

void managers::Window::resetInput()
{
  lastCursorX = 0.0;
  lastCursorY = 0.0;
  hasCursor = false;
  cursorDelta = {};
  scrollDelta = 0.0f;
  cursorCaptured = false;
}

void managers::Window::cursorPositionCallback(GLFWwindow* glfwWindow, double x, double y)
{
  auto* self = static_cast<Window*>(glfwGetWindowUserPointer(glfwWindow));
  if (self == nullptr) {
    return;
  }
  if (!self->hasCursor) {
    self->lastCursorX = x;
    self->lastCursorY = y;
    self->hasCursor = true;
    return;
  }
  self->cursorDelta.x += static_cast<float>(x - self->lastCursorX);
  self->cursorDelta.y += static_cast<float>(y - self->lastCursorY);
  self->lastCursorX = x;
  self->lastCursorY = y;
}

void managers::Window::scrollCallback(
  GLFWwindow* glfwWindow,
  double,
  double yOffset
)
{
  auto* self = static_cast<Window*>(glfwGetWindowUserPointer(glfwWindow));
  if (self != nullptr) {
    self->scrollDelta += static_cast<float>(yOffset);
  }
}

void managers::Window::framebufferSizeCallback(
  GLFWwindow*,
  int width,
  int height
)
{
  glViewport(0, 0, width, height);
}

void managers::Window::keyCallback(
  GLFWwindow* glfwWindow,
  int key,
  int scancode,
  int action,
  int mods
)
{
  auto* self = static_cast<Window*>(glfwGetWindowUserPointer(glfwWindow));
  if (self == nullptr) {
    return;
  }
  if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
    self->close();
  }
  std::vector<KeyCallback> callbacks;
  callbacks.reserve(self->keyCallbacks.size());
  for (const auto& entry : self->keyCallbacks) {
    callbacks.push_back(entry.second);
  }
  for (const KeyCallback& callback : callbacks) {
    callback(key, scancode, action, mods);
  }
}

bool managers::Window::shouldClose() const
{
  return glfwWindowShouldClose(requireWindow()) == GLFW_TRUE;
}

void managers::Window::update()
{
  GLFWwindow* current = requireWindow();
  glfwSwapBuffers(current);
  glfwPollEvents();
}

void managers::Window::close()
{
  if (window != nullptr) {
    glfwSetWindowShouldClose(window, GLFW_TRUE);
  }
}

void managers::Window::setVsync(bool enabled)
{
  requireWindow();
  glfwSwapInterval(enabled ? 1 : 0);
  vsync = enabled;
}

bool managers::Window::isVsyncEnabled() const
{
  return vsync;
}

bool managers::Window::isKeyDown(int key) const
{
  return glfwGetKey(requireWindow(), key) == GLFW_PRESS;
}

bool managers::Window::isMouseButtonDown(int button) const
{
  return glfwGetMouseButton(requireWindow(), button) == GLFW_PRESS;
}

void managers::Window::setCursorCaptured(bool captured)
{
  GLFWwindow* current = requireWindow();
  if (cursorCaptured == captured) {
    return;
  }
  glfwSetInputMode(
    current,
    GLFW_CURSOR,
    captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL
  );
  cursorCaptured = captured;
  scrollDelta = 0.0f;
  resetCursorTracking();
}

bool managers::Window::isCursorCaptured() const
{
  requireWindow();
  return cursorCaptured;
}

Vec2 managers::Window::consumeCursorDelta()
{
  requireWindow();
  const Vec2 result = cursorDelta;
  cursorDelta = {};
  return result;
}

float managers::Window::consumeScrollDelta()
{
  requireWindow();
  const float result = scrollDelta;
  scrollDelta = 0.0f;
  return result;
}

int managers::Window::addKeyCallback(KeyCallback callback)
{
  requireWindow();
  if (!callback) {
    throw exc::gl::InvalidWindowArgumentError("Key callback must not be empty");
  }
  const int callbackId = ++nextCallbackId;
  keyCallbacks.emplace(callbackId, std::move(callback));
  return callbackId;
}

void managers::Window::removeKeyCallback(int callbackId)
{
  keyCallbacks.erase(callbackId);
}

int managers::Window::getFramebufferWidth() const
{
  int width = 0;
  int height = 0;
  glfwGetFramebufferSize(requireWindow(), &width, &height);
  return width;
}

int managers::Window::getFramebufferHeight() const
{
  int width = 0;
  int height = 0;
  glfwGetFramebufferSize(requireWindow(), &width, &height);
  return height;
}

GLFWwindow* managers::Window::getGLFWWindow() const
{
  return window;
}
