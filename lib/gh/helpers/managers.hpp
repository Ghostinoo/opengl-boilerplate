#pragma once

#include <functional>
#include <map>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <gh/math.hpp>

namespace managers
{

class Window
{
public:
  using KeyCallback = std::function<void(int key, int scancode, int action, int mods)>;

private:
  GLFWwindow* window = nullptr;
  double lastCursorX = 0.0;
  double lastCursorY = 0.0;
  bool hasCursor = false;
  Vec2 cursorDelta{};
  float scrollDelta = 0.0f;
  bool cursorCaptured = false;
  bool vsync = true;
  std::map<int, KeyCallback> keyCallbacks;
  int nextCallbackId = 0;

  GLFWwindow* requireWindow() const;
  void resetCursorTracking();
  void resetInput();

  static void cursorPositionCallback(GLFWwindow* glfwWindow, double x, double y);
  static void scrollCallback(GLFWwindow* glfwWindow, double xOffset, double yOffset);
  static void framebufferSizeCallback(GLFWwindow* glfwWindow, int width, int height);
  static void keyCallback(
    GLFWwindow* glfwWindow,
    int key,
    int scancode,
    int action,
    int mods
  );

public:
  Window(unsigned int width, unsigned int height, const char* name, bool resizable = false);
  ~Window() noexcept;

  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;
  Window(Window&& other) noexcept;
  Window& operator=(Window&& other) noexcept;

  bool shouldClose() const;
  void update();
  void close();

  void setVsync(bool enabled);
  bool isVsyncEnabled() const;

  bool isKeyDown(int key) const;
  bool isMouseButtonDown(int button) const;
  void setCursorCaptured(bool captured);
  bool isCursorCaptured() const;
  Vec2 consumeCursorDelta();
  float consumeScrollDelta();

  int addKeyCallback(KeyCallback callback);
  void removeKeyCallback(int callbackId);

  int getFramebufferWidth() const;
  int getFramebufferHeight() const;
  GLFWwindow* getGLFWWindow() const;
};

} // namespace managers
