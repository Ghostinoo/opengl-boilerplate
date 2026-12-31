#include <chrono>
#include <cmath>
#include <iostream>
#include <memory>
#include <vector>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>
#include <gh/scene.hpp>

namespace
{

constexpr int WINDOW_WIDTH = 900;
constexpr int WINDOW_HEIGHT = 650;
constexpr float PI = 3.14159265358979323846f;

enum class CameraMode
{
  Follow,
  Free,
  Manual
};

void printControls()
{
  std::cout
    << "Scene tour controls:\n"
    << "  1: free camera (W/A/S/D, Shift up, Ctrl down, mouse look; captures cursor)\n"
    << "  2: follow camera (left-drag orbit, scroll wheel zoom)\n"
    << "  3: fixed manual camera\n"
    << "  Esc: quit\n";
}

std::vector<Vertex> dynamicQuad(float length)
{
  constexpr float width = 0.4f;
  const Vec3 normal{ 0.0f, 0.0f, 1.0f };
  return {
    Vertex{ { 0.0f, 0.0f, 0.0f }, normal },
    Vertex{ { length, 0.0f, 0.0f }, normal },
    Vertex{ { length, width, 0.0f }, normal },
    Vertex{ { 0.0f, width, 0.0f }, normal }
  };
}

} // namespace

int main()
{
  try {
    managers::window::init(WINDOW_WIDTH, WINDOW_HEIGHT, "Scene tour", false);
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
      .color = { 0.25f, 0.27f, 0.30f, 1.0f },
      .size = { 10.0f, 10.0f, 1.0f }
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
      .position = { 0.0f, 0.0f, 0.65f },
      .radius = 0.1f,
      .height = 1.2f
    });

    RigidNode& arm = scene.rigid();
    arm.setPosition({ 0.0f, 0.0f, 1.2f });
    arm.add(Primitive::Cylinder, {
      .color = { 0.75f, 0.76f, 0.80f, 1.0f },
      .position = { 0.7f, 0.0f, 0.0f },
      .rotation = Quat::fromAxisAngle({ 0.0f, 1.0f, 0.0f }, PI * 0.5f),
      .radius = 0.06f,
      .height = 1.4f
    });
    arm.add(Primitive::Sphere, {
      .color = { 1.0f, 0.45f, 0.10f, 1.0f },
      .position = { 1.4f, 0.0f, 0.0f },
      .radius = 0.16f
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

    FollowCameraController followCamera(arm, 5.0f);
    FreeCameraController freeCamera;
    CameraMode cameraMode = CameraMode::Follow;
    std::cout << "camera: follow\n";

    bool previousOne = false;
    bool previousTwo = false;
    bool previousThree = false;
    const auto startTime = std::chrono::steady_clock::now();
    auto previousTime = startTime;

    while (!managers::window::shouldClose()) {
      const auto now = std::chrono::steady_clock::now();
      const float dt = std::chrono::duration<float>(now - previousTime).count();
      previousTime = now;
      const float elapsed = std::chrono::duration<float>(now - startTime).count();

      const bool one = managers::window::isKeyDown(GLFW_KEY_1);
      const bool two = managers::window::isKeyDown(GLFW_KEY_2);
      const bool three = managers::window::isKeyDown(GLFW_KEY_3);
      if (one && !previousOne) {
        cameraMode = CameraMode::Free;
        managers::window::setCursorCaptured(true);
        managers::window::consumeCursorDelta();
        managers::window::consumeScrollDelta();
        camera.setPosition({ 0.0f, -4.0f, 2.0f });
        std::cout << "camera: free\n";
      } else if (two && !previousTwo) {
        cameraMode = CameraMode::Follow;
        managers::window::setCursorCaptured(false);
        managers::window::consumeCursorDelta();
        managers::window::consumeScrollDelta();
        std::cout << "camera: follow\n";
      } else if (three && !previousThree) {
        cameraMode = CameraMode::Manual;
        managers::window::setCursorCaptured(false);
        managers::window::consumeCursorDelta();
        managers::window::consumeScrollDelta();
        camera.lookAt({ 4.0f, -5.0f, 3.0f }, { 0.0f, 0.0f, 1.0f });
        std::cout << "camera: manual\n";
      }
      previousOne = one;
      previousTwo = two;
      previousThree = three;

      arm.setRotation(
        Quat::fromAxisAngle({ 0.0f, 0.0f, 1.0f }, 0.7f * std::sin(0.8f * elapsed))
      );
      dynamicMesh->setVertices(
        dynamicQuad(0.6f + 0.4f * std::sin(2.0f * elapsed))
      );

      if (cameraMode == CameraMode::Free) {
        freeCamera.update(camera, dt);
      } else if (cameraMode == CameraMode::Follow) {
        followCamera.update(camera);
      }

      scene.draw(camera);
      managers::window::update();
    }

    managers::window::setCursorCaptured(false);
  } catch (const exc::base::AppError& e) {
    std::cerr << e.fullInfo() << std::endl;
    return -1;
  }

  managers::window::destroy();
  return 0;
}
