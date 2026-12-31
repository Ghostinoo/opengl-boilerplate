#include <cmath>
#include <iostream>

#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>
#include <gh/scene.hpp>

constexpr int WINDOW_WIDTH = 800;
constexpr int WINDOW_HEIGHT = 600;

int main()
{
  try {
    managers::window::init(WINDOW_WIDTH, WINDOW_HEIGHT, "OpenGL Window", false);

    Scene scene;
    Camera camera;
    camera.setPerspective(
      1.04719755f,
      static_cast<float>(WINDOW_WIDTH) / static_cast<float>(WINDOW_HEIGHT),
      0.1f,
      100.0f
    );
    camera.lookAt({ 3.0f, 3.0f, 2.5f }, { 0.0f, 0.0f, 1.0f });

    RigidNode& pendulum = scene.rigid();
    pendulum.setPosition({ 0.0f, 0.0f, 1.5f });
    pendulum.add(Primitive::Cylinder, {
      .color = { 0.65f, 0.65f, 0.65f, 1.0f },
      .position = { 0.0f, 0.0f, -0.5f },
      .radius = 0.05f,
      .height = 1.0f
    });
    pendulum.add(Primitive::Sphere, {
      .color = { 1.0f, 0.5f, 0.1f, 1.0f },
      .position = { 0.0f, 0.0f, -1.0f },
      .radius = 0.12f
    });

    RigidNode& ground = scene.rigid();
    ground.add(Primitive::Plane, {
      .color = { 0.25f, 0.27f, 0.30f, 1.0f },
      .size = { 8.0f, 8.0f, 1.0f }
    });

    while (!managers::window::shouldClose()) {
      // Demo simulation state: a pendulum swinging about a horizontal axis.
      const float angle = 0.5f * static_cast<float>(std::sin(glfwGetTime()));
      pendulum.setRotation(Quat::fromAxisAngle({ 0.0f, 1.0f, 0.0f }, angle));

      scene.draw(camera);
      managers::window::update();
    }
  } catch (const exc::base::AppError& e) {
    std::cerr << e.fullInfo() << std::endl;
    return -1;
  }

  managers::window::destroy();
  return 0;
}
