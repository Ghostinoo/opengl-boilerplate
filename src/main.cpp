#include <iostream>
#include <vector>

#include <glad/glad.h>

#include <gh/buffers.hpp>
#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>
#include <gh/shaders.hpp>

constexpr int WINDOW_WIDTH = 800;
constexpr int WINDOW_HEIGHT = 600;

// Demo scene: one triangle with per-vertex positions and colors.
const float vertices[] = {
  -0.5f, -0.5f, 1.0f,
   0.5f, -0.5f, 0.0f,
   0.0f,  0.5f, 0.0f
};
const float colors[] = {
  1.0f, 0.0f, 0.0f,
  0.0f, 1.0f, 0.0f,
  0.0f, 0.0f, 1.0f
};
const unsigned int indices[] = {
  0, 1, 2
};

const std::vector<VAO::VertexBufferConfig> vboConfigs = {
  {
    .attributes = {
      { "aPos", BufferDataType::Float, 3 }
    },
    .bufferData = { vertices, sizeof(vertices), GL_STATIC_DRAW }
  },
  {
    .attributes = {
      { "aColor", BufferDataType::Float, 3 }
    },
    .bufferData = { colors, sizeof(colors), GL_STATIC_DRAW }
  }
};

const VAO::BufferData eboConfig = {
  indices, sizeof(indices), GL_STATIC_DRAW
};

int main()
{
  try {
    managers::window::init(WINDOW_WIDTH, WINDOW_HEIGHT, "OpenGL Window", false);

    ShaderProgram shaderProgram({
      { ShaderType::Vertex, {"shaders/base.vert"} },
      { ShaderType::Fragment, {"shaders/base.frag"} }
    });

    VAO vao(shaderProgram, vboConfigs, eboConfig);

    while (!managers::window::shouldClose()) {
      glClearColor(0.2f, 0.4f, 0.6f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);

      shaderProgram.use();
      vao.bind();
      glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_INT, nullptr);

      managers::window::update();
    }
  } catch (const exc::base::AppError& e) {
    std::cerr << e.fullInfo() << std::endl;
    return -1;
  }

  managers::window::destroy();
  return 0;
}
