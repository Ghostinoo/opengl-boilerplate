#include <iostream>
#include <vector>

#include <glad/glad.h>

#include <gh/buffers.hpp>
#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>
#include <gh/helpers/uniform.hpp>
#include <gh/shaders.hpp>
#include <gh/textures.hpp>

namespace
{

constexpr int WINDOW_WIDTH = 800;
constexpr int WINDOW_HEIGHT = 600;

} // namespace

int main()
{
  try {
    managers::window::init(WINDOW_WIDTH, WINDOW_HEIGHT, "Textured quad", false);

    ShaderProgram program({
      { ShaderType::Vertex, { "shaders/textured.vert" } },
      { ShaderType::Fragment, { "shaders/textured.frag" } }
    });

    const float vertices[] = {
      -0.7f, -0.7f, 0.0f, 0.0f, 0.0f,
       0.7f, -0.7f, 0.0f, 1.0f, 0.0f,
       0.7f,  0.7f, 0.0f, 1.0f, 1.0f,
      -0.7f,  0.7f, 0.0f, 0.0f, 1.0f
    };
    const unsigned int indices[] = { 0, 1, 2, 0, 2, 3 };
    const std::vector<VAO::VertexBufferConfig> vboConfigs = {
      {
        .attributes = {
          { "aPos", BufferDataType::Float, 3 },
          { "aUV", BufferDataType::Float, 2 }
        },
        .bufferData = { vertices, sizeof(vertices), GL_STATIC_DRAW }
      }
    };
    const VAO::BufferData eboConfig = { indices, sizeof(indices), GL_STATIC_DRAW };
    VAO vao(program, vboConfigs, eboConfig);

    const std::vector<unsigned char> pixels = {
      40, 44, 55, 255,   60, 66, 82, 255,   40, 44, 55, 255,   60, 66, 82, 255,
      60, 66, 82, 255,   40, 44, 55, 255,   60, 66, 82, 255,   40, 44, 55, 255,
      40, 44, 55, 255,   60, 66, 82, 255,   40, 44, 55, 255,   60, 66, 82, 255,
      60, 66, 82, 255,   40, 44, 55, 255,   60, 66, 82, 255,   40, 44, 55, 255
    };
    Texture texture(4, 4, TextureFormat::Rgba8, pixels.data());

    const std::vector<unsigned char> highlight = {
      255, 190, 60, 255,   255, 190, 60, 255,
      60, 140, 255, 255,   60, 140, 255, 255
    };
    texture.uploadRegion(highlight.data(), 1, 1, 2, 2);
    texture.setWrapping(TextureWrapping::ClampToEdge, TextureWrapping::ClampToEdge);
    texture.setFiltering(TextureFilter::Linear, TextureFilter::Linear);
    texture.generateMipmaps();

    Uniform sampler("uTexture", program);
    sampler.set(0);

    while (!managers::window::shouldClose()) {
      glClearColor(0.06f, 0.07f, 0.09f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);

      program.use();
      vao.bind();
      texture.bind(0);
      glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);

      managers::window::update();
    }
  } catch (const exc::base::AppError& e) {
    std::cerr << e.fullInfo() << std::endl;
    return -1;
  }

  managers::window::destroy();
  return 0;
}
