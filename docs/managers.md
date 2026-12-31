# Window (`managers::Window`)

Header: `<gh/helpers/managers.hpp>` (includes GLAD, GLFW and `<gh/math.hpp>` for
`Vec2`). This module owns the single GLFW window, the OpenGL 4.6 core context,
GLAD loading, the event loop and the input state used by the camera
controllers.

```cpp
namespace managers {

class Window
{
public:
  using KeyCallback = std::function<void(int key, int scancode, int action, int mods)>;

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

}
```

## Lifecycle

- Constructing `Window` initializes GLFW, requests an OpenGL 4.6 core context,
  creates the window, makes its context current, loads GLAD, installs the
  callbacks, sets the viewport to the framebuffer size and enables vsync.
- The constructor is the only place that can fail with initialization errors;
  on any failure it cleans up GLFW/GLAD state before throwing. The destructor
  destroys the window and terminates GLFW.
- Create the `Window` **before** GL objects (shaders, textures, `Scene`, ...)
  and declare it before them in the same scope so they are destroyed first.
  Destroying GL objects after the window is gone is invalid.
- One window per process: constructing a second `Window` while one exists
  throws `exc::gl::GLFWInitializationError`. `Window` is non-copyable and
  movable (`noexcept`); moving transfers the window and input state, and a
  moved-from object must not be used for window operations.
- Exceptions after construction no longer leak the window: stack unwinding
  destroys it.
- The `getGLFWWindow()` escape hatch exposes the raw `GLFWwindow*` for direct
  GLFW calls. All calls must stay on the thread that created the window.

## Window and frame functions

| Function | Behavior |
|---|---|
| `shouldClose() const` | Whether the window should close (close button, `close()`, or Escape). |
| `update()` | Swaps buffers, then polls events (callbacks run here). |
| `close()` | Sets the should-close flag. |
| `setVsync(bool enabled)` | Calls `glfwSwapInterval(1)` or `(0)`. Vsync is **enabled by default**. |
| `isVsyncEnabled() const` | The last vsync setting. |
| `getFramebufferWidth()` / `getFramebufferHeight()` | Current framebuffer size in pixels (useful for `Camera::setAspect`). |
| `getGLFWWindow() const` | The underlying `GLFWwindow*` (null for a moved-from object). |

The viewport is set to the framebuffer size at construction and updated by the
internal framebuffer-size callback on resize. Camera aspect ratios are not
updated automatically; call `Camera::setAspect` with
`getFramebufferWidth() / getFramebufferHeight()` when needed.

## Input state

Key and mouse-button constants are GLFW's (`GLFW_KEY_W`,
`GLFW_MOUSE_BUTTON_LEFT`, ...). Methods on a moved-from window throw
`exc::gl::GLFWNotInitialized`.

| Function | Behavior |
|---|---|
| `bool isKeyDown(int key)` | True while the key is pressed (polled). |
| `bool isMouseButtonDown(int button)` | True while the mouse button is pressed. |
| `void setCursorCaptured(bool captured)` | Captures (`GLFW_CURSOR_DISABLED`, hidden/locked mouse-look) or releases (`GLFW_CURSOR_NORMAL`) the cursor. Resets cursor/scroll tracking. |
| `bool isCursorCaptured()` | Current capture state. |
| `Vec2 consumeCursorDelta()` | Mouse movement since the last call, in screen pixels, then resets it. |
| `float consumeScrollDelta()` | Scroll wheel movement since the last call, in wheel steps, then resets it. |

Cursor position and scroll are tracked by internal GLFW callbacks; do not
replace them with `glfwSetCursorPosCallback` / `glfwSetScrollCallback`
yourself. Deltas accumulate until consumed.

## Key callbacks

```cpp
int callbackId = window.addKeyCallback(
  [](int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_R && action == GLFW_PRESS) {
      // react to a press
    }
  }
);
// later:
window.removeKeyCallback(callbackId);
```

- Any number of key callbacks can be registered; each `addKeyCallback` returns
  a positive id used to remove it. A callback must not be empty (throws
  `exc::gl::InvalidWindowArgumentError`).
- Escape still closes the window when pressed; the default close action runs
  before the registered callbacks. Registering callbacks does not replace it.
- Callbacks run during `update()` (inside `glfwPollEvents`). Adding or removing
  callbacks from inside a callback is safe (the dispatch list is copied).
- Only key events have callbacks; mouse and scroll are polled/consumed through
  the input state above.

## Error reporting and debug output

- A GLFW error callback is installed: GLFW errors are printed to stderr and the
  last one is appended to initialization exception messages (for example a
  failed window creation reports the GLFW reason).
- In builds **without** `NDEBUG` (the default and `make debug`), a debug
  OpenGL context is requested and a GL debug callback is installed: messages
  (except notifications) are printed to stderr as
  `OpenGL debug (high|medium|low, id N): ...`. Builds with `-DNDEBUG`
  (`make release`) do not request a debug context or install the callback.
- Argument errors constructed before GLFW is touched (zero width/height, null
  name) throw `exc::gl::InvalidWindowArgumentError`.

## Example

```cpp
#include <iostream>

#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>

int main()
{
  try {
    managers::Window window(800, 600, "OpenGL Window", false);

    while (!window.shouldClose()) {
      glClearColor(0.2f, 0.4f, 0.6f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
      window.update();
    }
  } catch (const exc::base::AppError& e) {
    std::cerr << e.fullInfo() << std::endl;
    return -1;
  }

  return 0;
}
```

## Errors

| Exception | Raised when |
|---|---|
| `exc::gl::GLFWInitializationError` | A window already exists; GLFW initialization or window creation failed (message includes the GLFW error). |
| `exc::gl::GLADInitializationError` | GLAD loader initialization failed during construction. |
| `exc::gl::InvalidWindowArgumentError` | Zero width or height, null window name, or an empty key callback. |
| `exc::gl::GLFWNotInitialized` | A method was called on a moved-from window. |

All derive from `exc::base::AppError`; see [Exceptions](exceptions.md).

## Current limits

- One window per process (global GLFW lifecycle); no multi-window support.
- Per-window callbacks exist only for keys; mouse/cursor/scroll are internal
  input state (polled) and cannot be replaced. No text input, joystick or drop
  callbacks.
- Debug output is compile-time controlled (`NDEBUG`), not a runtime option.
- Rendering requires an OpenGL 4.6 core context; there is no fallback version.
- Camera aspect ratio is not updated automatically on framebuffer resize.

## Related

- [Shaders](shaders.md) and [Buffers and VAOs](buffers.md) need the context and
  GLAD loaded by `Window`.
- [Scene](scene.md) camera controllers take a `managers::Window&` for input.
