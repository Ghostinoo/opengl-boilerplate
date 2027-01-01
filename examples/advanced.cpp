#include <chrono>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <memory>
#include <vector>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <gh/buffers.hpp>
#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>
#include <gh/helpers/uniform.hpp>
#include <gh/scene.hpp>
#include <gh/shaders.hpp>
#include <gh/textures.hpp>

namespace
{

constexpr int WINDOW_WIDTH = 900;
constexpr int WINDOW_HEIGHT = 650;
constexpr float PI = 3.14159265358979323846f;
constexpr float ARM_PIVOT_HEIGHT = 1.2f;
constexpr float ARM_LENGTH = 1.4f;
constexpr std::size_t TRAIL_POINTS = 96;
constexpr float TRAIL_STEP = 0.03f;

constexpr float PANEL_LEFT = 0.74f;
constexpr float PANEL_RIGHT = 0.94f;
constexpr float PANEL_BOTTOM = 0.66f;
constexpr float PANEL_TOP = 0.94f;

enum class CameraMode
{
  Follow,
  Free,
  Manual
};

void printControls()
{
  std::cout
    << "Advanced example controls:\n"
    << "  1: free camera (W/A/S/D, Shift up, Ctrl down, mouse look; captures cursor)\n"
    << "  2: follow camera on the arm (left-drag orbit, scroll wheel zoom)\n"
    << "  3: fixed manual camera\n"
    << "  Esc: quit\n"
    << "The corner panel is a textured quad drawn with the low-level API.\n";
}

float armAngle(float elapsed)
{
  return 0.7f * std::sin(0.8f * elapsed);
}

Vec3 armTip(float elapsed)
{
  const float angle = armAngle(elapsed);
  return {
    ARM_LENGTH * std::cos(angle),
    ARM_LENGTH * std::sin(angle),
    ARM_PIVOT_HEIGHT
  };
}

std::vector<Vertex> trailVertices(float elapsed)
{
  std::vector<Vertex> vertices;
  vertices.reserve(TRAIL_POINTS);
  for (std::size_t i = 0; i < TRAIL_POINTS; ++i) {
    const float offset =
      static_cast<float>(TRAIL_POINTS - 1 - i) * TRAIL_STEP;
    vertices.push_back({
      armTip(elapsed - offset),
      { 0.0f, 0.0f, 1.0f },
      { 0.0f, 0.0f }
    });
  }
  return vertices;
}

std::vector<unsigned int> trailIndices()
{
  std::vector<unsigned int> indices(TRAIL_POINTS);
  for (std::size_t i = 0; i < TRAIL_POINTS; ++i) {
    indices[i] = static_cast<unsigned int>(i);
  }
  return indices;
}

std::vector<Vertex> dynamicQuad(float length)
{
  constexpr float width = 0.4f;
  const Vec3 normal{ 0.0f, 0.0f, 1.0f };
  return {
    Vertex{ { 0.0f, 0.0f, 0.0f }, normal, { 0.0f, 0.0f } },
    Vertex{ { length, 0.0f, 0.0f }, normal, { 1.0f, 0.0f } },
    Vertex{ { length, width, 0.0f }, normal, { 1.0f, 1.0f } },
    Vertex{ { 0.0f, width, 0.0f }, normal, { 0.0f, 1.0f } }
  };
}

std::shared_ptr<Texture> makeGroundTexture()
{
  constexpr int size = 64;
  constexpr int cell = 16;
  constexpr int majorCell = 32;
  std::vector<unsigned char> pixels(static_cast<std::size_t>(size * size * 4));
  for (int y = 0; y < size; ++y) {
    for (int x = 0; x < size; ++x) {
      const bool isMajor = (x % majorCell == 0) || (y % majorCell == 0);
      const bool isMinor = (x % cell == 0) || (y % cell == 0);
      const std::size_t index = static_cast<std::size_t>((y * size + x) * 4);
      unsigned char red = 40;
      unsigned char green = 46;
      unsigned char blue = 54;
      if (isMinor) {
        red = 86;
        green = 100;
        blue = 116;
      }
      if (isMajor) {
        red = 150;
        green = 165;
        blue = 185;
      }
      pixels[index] = red;
      pixels[index + 1] = green;
      pixels[index + 2] = blue;
      pixels[index + 3] = 255;
    }
  }
  auto texture = std::make_shared<Texture>(
    size,
    size,
    TextureFormat::Rgba8,
    pixels.data()
  );
  texture->setWrapping(TextureWrapping::Repeat, TextureWrapping::Repeat);
  texture->setFiltering(TextureFilter::LinearMipmapLinear, TextureFilter::Linear);
  texture->generateMipmaps();
  return texture;
}

} // namespace

int main()
{
  try {
    managers::Window window(WINDOW_WIDTH, WINDOW_HEIGHT, "Advanced example", false);
    printControls();

    Scene scene;
    scene.setBackgroundColor({ 0.08f, 0.09f, 0.11f, 1.0f });
    scene.setSunDirection({ 0.4f, -0.5f, 0.8f });
    scene.setSunColor({ 1.0f, 0.98f, 0.94f });
    scene.setAmbient({ 0.22f, 0.22f, 0.24f });

    Camera camera;
    camera.setPerspective(
      1.04719755f,
      static_cast<float>(WINDOW_WIDTH) / static_cast<float>(WINDOW_HEIGHT),
      0.1f,
      100.0f
    );
    camera.lookAt({ 4.0f, -5.0f, 3.0f }, { 0.0f, 0.0f, 1.0f });

    RigidNode& ground = scene.rigid();
    ground.add(Primitive::Plane, {
      .color = { 1.0f, 1.0f, 1.0f, 1.0f },
      .size = { 10.0f, 10.0f, 1.0f },
      .texture = makeGroundTexture(),
      .uvScale = { 5.0f, 5.0f }
    });

    RigidNode& stand = scene.rigid();
    stand.add(Primitive::Cylinder, {
      .color = { 0.20f, 0.22f, 0.25f, 1.0f },
      .position = { 0.0f, 0.0f, 0.05f },
      .radius = 0.4f,
      .height = 0.1f
    });
    stand.add(Primitive::Cylinder, {
      .color = { 0.32f, 0.35f, 0.38f, 1.0f },
      .position = { 0.0f, 0.0f, 0.60f },
      .radius = 0.1f,
      .height = 1.2f
    });

    RigidNode& arm = scene.rigid();
    arm.setPosition({ 0.0f, 0.0f, ARM_PIVOT_HEIGHT });
    arm.add(Primitive::Cylinder, {
      .color = { 0.75f, 0.76f, 0.80f, 1.0f },
      .position = { ARM_LENGTH * 0.5f, 0.0f, 0.0f },
      .rotation = Quat::fromAxisAngle({ 0.0f, 1.0f, 0.0f }, PI * 0.5f),
      .radius = 0.06f,
      .height = ARM_LENGTH
    });
    RigidNode& wrist = arm.addRigid();
    wrist.setPosition({ ARM_LENGTH, 0.0f, 0.0f });
    wrist.add(Primitive::Sphere, {
      .color = { 1.0f, 0.45f, 0.10f, 1.0f },
      .radius = 0.16f
    });
    wrist.add(Primitive::Box, {
      .color = { 0.30f, 0.80f, 0.95f, 1.0f },
      .position = { 0.0f, 0.0f, 0.28f },
      .size = { 0.14f, 0.14f, 0.24f }
    });

    RigidNode& props = scene.rigid();
    props.add(loadObjMesh("examples/assets/cube.obj"), {
      .color = { 0.25f, 0.55f, 0.90f, 1.0f },
      .position = { -2.0f, 1.3f, 0.5f }
    });
    props.add(loadStlMesh("examples/assets/tetra.stl"), {
      .color = { 0.85f, 0.30f, 0.30f, 1.0f },
      .position = { 2.2f, 1.2f, 0.0f }
    });

    auto dynamicMesh = std::make_shared<DynamicMesh>(
      dynamicQuad(0.6f),
      std::vector<unsigned int>{ 0, 1, 2, 0, 2, 3 }
    );
    RigidNode& display = scene.rigid();
    display.setPosition({ -2.0f, -1.2f, 0.02f });
    display.add(dynamicMesh, { .color = { 0.20f, 0.80f, 0.60f, 1.0f } });

    auto trailMesh = std::make_shared<DynamicMesh>(
      trailVertices(0.0f),
      trailIndices(),
      DrawMode::LineStrip
    );
    RigidNode& trail = scene.rigid();
    trail.add(trailMesh, { .color = { 0.95f, 0.55f, 0.95f, 1.0f } });

    std::vector<Vec3> ringPoints;
    for (int i = 0; i < 64; ++i) {
      const float angle = 2.0f * PI * static_cast<float>(i) / 64.0f;
      ringPoints.push_back({
        1.6f * std::cos(angle),
        1.6f * std::sin(angle),
        0.02f
      });
    }
    RigidNode& ring = scene.rigid();
    ring.add(makeLineMesh(ringPoints, true), {
      .color = { 0.35f, 0.75f, 1.0f, 1.0f }
    });

    RigidNode& axes = scene.rigid();
    axes.setPosition({ -2.0f, -1.2f, 0.05f });
    axes.add(makeLineSegmentsMesh({ { 0.0f, 0.0f, 0.0f }, { 0.8f, 0.0f, 0.0f } }), {
      .color = { 1.0f, 0.25f, 0.20f, 1.0f }
    });
    axes.add(makeLineSegmentsMesh({ { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.8f, 0.0f } }), {
      .color = { 0.25f, 0.90f, 0.35f, 1.0f }
    });
    axes.add(makeLineSegmentsMesh({ { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.8f } }), {
      .color = { 0.30f, 0.50f, 1.0f, 1.0f }
    });

    std::vector<Vec3> cloudPoints;
    for (int i = 0; i < 24; ++i) {
      const float t = static_cast<float>(i) / 23.0f;
      const float angle = 5.0f * t;
      cloudPoints.push_back({
        2.0f + 0.5f * std::cos(angle),
        -1.4f + 0.5f * std::sin(angle),
        0.1f + t
      });
    }
    RigidNode& cloud = scene.rigid();
    cloud.add(makePointCloudMesh(cloudPoints), {
      .color = { 1.0f, 0.85f, 0.25f, 1.0f }
    });

    ShaderProgram panelProgram({
      { ShaderType::Vertex, { "shaders/textured.vert" } },
      { ShaderType::Fragment, { "shaders/textured.frag" } }
    });
    const float panelVertices[] = {
      PANEL_LEFT, PANEL_BOTTOM, 0.0f, 0.0f, 0.0f,
      PANEL_RIGHT, PANEL_BOTTOM, 0.0f, 1.0f, 0.0f,
      PANEL_RIGHT, PANEL_TOP, 0.0f, 1.0f, 1.0f,
      PANEL_LEFT, PANEL_TOP, 0.0f, 0.0f, 1.0f
    };
    const unsigned int panelIndices[] = { 0, 1, 2, 0, 2, 3 };
    const std::vector<VAO::VertexBufferConfig> panelVboConfigs = {
      {
        .attributes = {
          { "aPos", BufferDataType::Float, 3 },
          { "aUV", BufferDataType::Float, 2 }
        },
        .bufferData = {
          panelVertices, sizeof(panelVertices), BufferUsage::StaticDraw
        }
      }
    };
    const VAO::BufferData panelEboConfig = {
      panelIndices, sizeof(panelIndices), BufferUsage::StaticDraw
    };
    VAO panelVao(panelProgram, panelVboConfigs, panelEboConfig);

    const std::vector<unsigned char> pixels = {
      28, 32, 42, 255,   44, 50, 64, 255,   28, 32, 42, 255,   44, 50, 64, 255,
      44, 50, 64, 255,   28, 32, 42, 255,   44, 50, 64, 255,   28, 32, 42, 255,
      28, 32, 42, 255,   44, 50, 64, 255,   28, 32, 42, 255,   44, 50, 64, 255,
      44, 50, 64, 255,   28, 32, 42, 255,   44, 50, 64, 255,   28, 32, 42, 255
    };
    Texture panelTexture(4, 4, TextureFormat::Rgba8, pixels.data());
    const std::vector<unsigned char> highlight = {
      255, 190, 60, 255,   255, 190, 60, 255,
      60, 140, 255, 255,   60, 140, 255, 255
    };
    panelTexture.uploadRegion(highlight.data(), 1, 1, 2, 2);
    panelTexture.setWrapping(
      TextureWrapping::ClampToEdge,
      TextureWrapping::ClampToEdge
    );
    panelTexture.setFiltering(TextureFilter::Linear, TextureFilter::Linear);
    panelTexture.generateMipmaps();

    Uniform panelSampler("uTexture", panelProgram);
    panelSampler.set(0);

    FollowCameraController followCamera(arm, 5.0f);
    FreeCameraController freeCamera;
    CameraMode cameraMode = CameraMode::Follow;
    std::cout << "camera: follow\n";

    bool previousOne = false;
    bool previousTwo = false;
    bool previousThree = false;
    const auto startTime = std::chrono::steady_clock::now();
    auto previousTime = startTime;

    while (!window.shouldClose()) {
      const auto now = std::chrono::steady_clock::now();
      const float dt = std::chrono::duration<float>(now - previousTime).count();
      previousTime = now;
      const float elapsed = std::chrono::duration<float>(now - startTime).count();

      const bool one = window.isKeyDown(GLFW_KEY_1);
      const bool two = window.isKeyDown(GLFW_KEY_2);
      const bool three = window.isKeyDown(GLFW_KEY_3);
      if (one && !previousOne) {
        cameraMode = CameraMode::Free;
        window.setCursorCaptured(true);
        window.consumeCursorDelta();
        window.consumeScrollDelta();
        camera.setPosition({ 0.0f, -4.0f, 2.0f });
        std::cout << "camera: free\n";
      } else if (two && !previousTwo) {
        cameraMode = CameraMode::Follow;
        window.setCursorCaptured(false);
        window.consumeCursorDelta();
        window.consumeScrollDelta();
        std::cout << "camera: follow\n";
      } else if (three && !previousThree) {
        cameraMode = CameraMode::Manual;
        window.setCursorCaptured(false);
        window.consumeCursorDelta();
        window.consumeScrollDelta();
        camera.lookAt({ 4.0f, -5.0f, 3.0f }, { 0.0f, 0.0f, 1.0f });
        std::cout << "camera: manual\n";
      }
      previousOne = one;
      previousTwo = two;
      previousThree = three;

      arm.setRotation(
        Quat::fromAxisAngle({ 0.0f, 0.0f, 1.0f }, armAngle(elapsed))
      );
      wrist.setRotation(
        Quat::fromAxisAngle({ 1.0f, 0.0f, 0.0f }, 0.9f * std::sin(1.7f * elapsed))
      );
      trailMesh->setVertices(trailVertices(elapsed));
      dynamicMesh->setVertices(
        dynamicQuad(0.6f + 0.4f * std::sin(2.0f * elapsed))
      );

      if (cameraMode == CameraMode::Free) {
        freeCamera.update(camera, window, dt);
      } else if (cameraMode == CameraMode::Follow) {
        followCamera.update(camera, window);
      }

      scene.draw(camera);

      glDisable(GL_DEPTH_TEST);
      panelProgram.use();
      panelVao.bind();
      panelTexture.bind(0);
      glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
      glEnable(GL_DEPTH_TEST);

      window.update();
    }

    window.setCursorCaptured(false);
  } catch (const exc::base::AppError& e) {
    std::cerr << e.fullInfo() << std::endl;
    return -1;
  }

  return 0;
}
