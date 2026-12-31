# Window (`managers::window`)

Header: `<gh/helpers/managers.hpp>` (includes GLAD and GLFW). This module wraps
GLFW: one global window, an OpenGL 4.6 core context, GLAD loading and a minimal
event loop.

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

}
```

## Lifecycle

1. Call `init` once. It initializes GLFW, requests OpenGL 4.6 core, creates the
   window, makes its context current, loads GLAD with
   `gladLoadGLLoader(glfwGetProcAddress)` and registers the default key
   callback (Escape closes the window).
2. Create GL objects (shaders, VAOs, ...) after `init`.
3. Every frame: draw, then call `update`.
4. Destroy GL objects before `destroy`, because the context dies with the
   window.

The global `window` pointer is exposed for direct GLFW calls. This module is
not thread-safe; GLFW calls must stay on the thread that created the window.
There is no RAII wrapper yet: if an exception escapes after `init` without
`destroy`, GLFW is only cleaned up at process exit.

## Functions

| Function | Behavior |
|---|---|
| `init(width, height, name, resizable = false)` | Creates the single window and GL context. Throws `exc::gl::GLFWInitializationError` if a window already exists or if GLFW initialization/window creation fails (after window-creation failure GLFW is terminated). Throws `exc::gl::GLADInitializationError` if GLAD fails to load; the window is destroyed first. |
| `destroy()` | Destroys the window, terminates GLFW and sets `window = nullptr`. No-op when there is no window. |
| `shouldClose()` | Returns whether the window should close (close button or `close()`). Throws `exc::gl::GLFWNotInitialized` if there is no window. |
| `update()` | Swaps buffers, then polls events. Throws `exc::gl::GLFWNotInitialized` if there is no window. |
| `close()` | Sets the should-close flag. No-op when there is no window. |
| `registerInputCallback(callback)` | Installs the GLFW key callback. Throws `exc::gl::GLFWNotInitialized` if there is no window. **It replaces the current key callback, including the default Escape handler.** |

Callbacks run during `glfwPollEvents()`, which happens inside `update()`, so a
callback can call `close()`.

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
| `exc::gl::GLFWNotInitialized` | `shouldClose`, `update` or `registerInputCallback` called without a window. |
| `exc::gl::GLADInitializationError` | GLAD loader initialization failed during `init`. |

All derive from `exc::base::AppError`; see [Exceptions](exceptions.md).

## Current limits

- One window per process, managed through global state.
- No viewport/framebuffer-size handling; `resizable = true` creates a resizable
  window but the viewport is not updated on resize yet.
- No vsync control (`glfwSwapInterval` is not called).
- Only the key callback is exposed; mouse, cursor, scroll and window callbacks
  are not wrapped yet.
- Rendering requires an OpenGL 4.6 core context; there is no fallback version.
- The default Escape handler is replaced by any custom key callback.

## Related

- [Shaders](shaders.md) and [Buffers and VAOs](buffers.md) need the context and
  GLAD loaded by `init`.
