#include <chrono>
#include <cmath>
#include <iostream>

#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>
#include <gh/scene.hpp>

namespace
{

constexpr int WINDOW_WIDTH = 800;
constexpr int WINDOW_HEIGHT = 600;

} // namespace

int main()
{
  try {
    managers::Window window(WINDOW_WIDTH, WINDOW_HEIGHT, "Simple example", false);

    Scene scene;
    Camera camera;
    camera.setPerspective(
      1.04719755f,
      static_cast<float>(WINDOW_WIDTH) / static_cast<float>(WINDOW_HEIGHT),
      0.1f,
      100.0f
    );
    camera.lookAt({ 3.5f, 3.5f, 2.5f }, { 0.0f, 0.0f, 1.0f });

    RigidNode& ground = scene.rigid();
    ground.add(Primitive::Plane, {
      .color = { 0.25f, 0.27f, 0.30f, 1.0f },
      .size = { 8.0f, 8.0f, 1.0f }
    });

    RigidNode& pendulum = scene.rigid();
    pendulum.setPosition({ 0.0f, 0.0f, 1.5f });
    pendulum.add(Primitive::Cylinder, {
      .color = { 0.70f, 0.72f, 0.76f, 1.0f },
      .position = { 0.0f, 0.0f, -0.5f },
      .radius = 0.05f,
      .height = 1.0f
    });
    pendulum.add(Primitive::Sphere, {
      .color = { 1.0f, 0.45f, 0.10f, 1.0f },
      .position = { 0.0f, 0.0f, -1.0f },
      .radius = 0.12f
    });

    std::cout << "Simple example: sine-driven pendulum. Esc quits.\n";

    const auto startTime = std::chrono::steady_clock::now();
    while (!window.shouldClose()) {
      const float elapsed = std::chrono::duration<float>(
        std::chrono::steady_clock::now() - startTime
      ).count();
      const float angle = 0.7f * std::sin(1.5f * elapsed);
      pendulum.setRotation(Quat::fromAxisAngle({ 0.0f, 1.0f, 0.0f }, angle));

      scene.draw(camera);
      window.update();
    }
  } catch (const exc::base::AppError& e) {
    std::cerr << e.fullInfo() << std::endl;
    return -1;
  }

  return 0;
}
