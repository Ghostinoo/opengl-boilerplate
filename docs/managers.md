# Window (`managers::window`)

Header: `<gh/helpers/managers.hpp>` (includes GLAD and GLFW; also `<gh/math.hpp>`
for `Vec2`). This module wraps GLFW: one global window, an OpenGL 4.6 core
context, GLAD loading, a minimal event loop and the input state used by the
camera controllers.

```cpp
namespace managers::window {

inline GLFWwindow* window = nullptr;

void init(unsigned int width, unsigned int height, const char* name, bool resizable = false);
void destroy();
bool shouldClose();
void update();
void registerInputCallback(
  void (*callback)(GLFWwindow* window, int key, int scancode, int action, int mods)
);
void close();

bool isKeyDown(int key);
bool isMouseButtonDown(int button);
void setCursorCaptured(bool captured);
bool isCursorCaptured();
Vec2 consumeCursorDelta();
float consumeScrollDelta();

}
```

## Lifecycle

1. Call `init` once. It initializes GLFW, requests OpenGL 4.6 core, creates the
   window, makes its context current, loads GLAD with
   `gladLoadGLLoader(glfwGetProcAddress)`, sets the viewport to the framebuffer
   size, installs the cursor-position, scroll and framebuffer-size callbacks,
   and registers the default key callback (Escape closes the window).
2. Create GL objects (shaders, VAOs, scenes, ...) after `init`.
3. Every frame: read input / update cameras, draw, then call `update`.
4. Destroy GL objects before `destroy`, because the context dies with the
   window.

The global `window` pointer is exposed for direct GLFW calls. This module is
not thread-safe; GLFW calls must stay on the thread that created the window.
There is no RAII wrapper yet: if an exception escapes after `init` without
`destroy`, GLFW is only cleaned up at process exit.

## Window functions

| Function | Behavior |
|---|---|
| `init(width, height, name, resizable = false)` | Creates the single window and GL context, viewport, input callbacks. Throws `exc::gl::GLFWInitializationError` if a window already exists or if GLFW initialization/window creation fails (after window-creation failure GLFW is terminated). Throws `exc::gl::GLADInitializationError` if GLAD fails to load; the window is destroyed first. |
| `destroy()` | Destroys the window, terminates GLFW, sets `window = nullptr` and clears input state. No-op when there is no window. |
| `shouldClose()` | Returns whether the window should close (close button or `close()`). Throws `exc::gl::GLFWNotInitialized` if there is no window. |
| `update()` | Swaps buffers, then polls events (callbacks run here). Throws `exc::gl::GLFWNotInitialized` if there is no window. |
| `close()` | Sets the should-close flag. No-op when there is no window. |
| `registerInputCallback(callback)` | Installs the GLFW key callback. Throws `exc::gl::GLFWNotInitialized` if there is no window. **It replaces the current key callback, including the default Escape handler.** |

Callbacks run during `glfwPollEvents()`, which happens inside `update()`, so a
callback can call `close()`.

The viewport is set to the framebuffer size at `init` and updated by the
internal framebuffer-size callback when the window is resized.

## Input state

Input functions require an initialized window (`exc::gl::GLFWNotInitialized`
otherwise). Key and mouse-button constants are GLFW's (`GLFW_KEY_W`,
`GLFW_MOUSE_BUTTON_LEFT`, ...).

| Function | Behavior |
|---|---|
| `bool isKeyDown(int key)` | True while the key is pressed (polled, works without callbacks). |
| `bool isMouseButtonDown(int button)` | True while the mouse button is pressed. |
| `void setCursorCaptured(bool captured)` | Captures (`GLFW_CURSOR_DISABLED`, hidden and locked mouse-look) or releases (`GLFW_CURSOR_NORMAL`) the cursor. Resets cursor/scroll tracking so there is no jump. |
| `bool isCursorCaptured()` | Current capture state. |
| `Vec2 consumeCursorDelta()` | Mouse movement since the last call, in screen pixels, then resets it to zero. |
| `float consumeScrollDelta()` | Scroll wheel movement since the last call, in wheel steps (usually ±1 per notch), then resets it to zero. |

The kernel installs internal GLFW callbacks for cursor position and scroll; do
not overwrite them with `glfwSetCursorPosCallback` / `glfwSetScrollCallback`
directly or the input state (and the camera controllers) stop updating. Only
cursor deltas are consumed; if no controller consumes them they accumulate.

## Example

```cpp
#include <iostream>

#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>

int main()
{
  try {
    managers::window::init(800, 600, "OpenGL Window", false);

    while (!managers::window::shouldClose()) {
      glClearColor(0.2f, 0.4f, 0.6f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
      managers::window::update();
    }
  } catch (const exc::base::AppError& e) {
    std::cerr << e.fullInfo() << std::endl;
    return -1;
  }

  managers::window::destroy();
  return 0;
}
```

## Errors

| Exception | Raised when |
|---|---|
| `exc::gl::GLFWInitializationError` | `init` called twice, GLFW initialization failure, window creation failure. |
| `exc::gl::GLFWNotInitialized` | `shouldClose`, `update`, `registerInputCallback` or any input function is used without a window. |
| `exc::gl::GLADInitializationError` | GLAD loader initialization failed during `init`. |

All derive from `exc::base::AppError`; see [Exceptions](exceptions.md).

## Current limits

- One window per process, managed through global state.
- No vsync control (`glfwSwapInterval` is not called).
- Only the key callback is exposed; mouse, scroll and cursor callbacks are
  internal input plumbing (not replaceable). Mouse buttons are only polled.
- Camera aspect ratio is not updated automatically on framebuffer resize; set
  it yourself with `Camera::setAspect`.
- Rendering requires an OpenGL 4.6 core context; there is no fallback version.
- The default Escape handler is replaced by any custom key callback.
- No text input, joystick or drop callbacks.

## Related

- [Shaders](shaders.md) and [Buffers and VAOs](buffers.md) need the context and
  GLAD loaded by `init`.
- [Scene](scene.md) camera controllers read this input state.
