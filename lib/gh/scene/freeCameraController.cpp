#include <gh/scene.hpp>

#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>

namespace
{

constexpr float PI = 3.14159265358979323846f;
constexpr float MAX_PITCH = 1.55334303f;

float clampPitch(float pitch)
{
  if (pitch > MAX_PITCH) {
    return MAX_PITCH;
  }
  if (pitch < -MAX_PITCH) {
    return -MAX_PITCH;
  }
  return pitch;
}

} // namespace

void FreeCameraController::update(Camera& camera, float dt)
{
  if (dt < 0.0f) {
    throw exc::scene::InvalidSceneArgumentError(
      "FreeCameraController update requires a non-negative time step"
    );
  }

  const Vec2 cursorDelta = managers::window::consumeCursorDelta();
  managers::window::consumeScrollDelta();
  if (managers::window::isCursorCaptured()) {
    yaw -= cursorDelta.x * mouseSensitivity;
    pitch = clampPitch(pitch - cursorDelta.y * mouseSensitivity);
  }

  const Quat base = Quat::fromAxisAngle({ 1.0f, 0.0f, 0.0f }, PI * 0.5f);
  const Quat yawRotation = Quat::fromAxisAngle({ 0.0f, 0.0f, 1.0f }, yaw);
  const Quat pitchRotation = Quat::fromAxisAngle({ 1.0f, 0.0f, 0.0f }, pitch);
  camera.setRotation(yawRotation * base * pitchRotation);

  Vec3 move{};
  const Quat rotation = camera.getRotation();
  const Vec3 forward = rotate(rotation, { 0.0f, 0.0f, -1.0f });
  const Vec3 right = rotate(rotation, { 1.0f, 0.0f, 0.0f });

  if (managers::window::isKeyDown(GLFW_KEY_W)) {
    move += forward;
  }
  if (managers::window::isKeyDown(GLFW_KEY_S)) {
    move -= forward;
  }
  if (managers::window::isKeyDown(GLFW_KEY_A)) {
    move -= right;
  }
  if (managers::window::isKeyDown(GLFW_KEY_D)) {
    move += right;
  }
  if (managers::window::isKeyDown(GLFW_KEY_LEFT_SHIFT)
      || managers::window::isKeyDown(GLFW_KEY_RIGHT_SHIFT)) {
    move += { 0.0f, 0.0f, 1.0f };
  }
  if (managers::window::isKeyDown(GLFW_KEY_LEFT_CONTROL)
      || managers::window::isKeyDown(GLFW_KEY_RIGHT_CONTROL)) {
    move -= { 0.0f, 0.0f, 1.0f };
  }

  if (length(move) > 0.0f) {
    camera.setPosition(camera.getPosition() + normalize(move) * (moveSpeed * dt));
  }
}

void FreeCameraController::setMoveSpeed(float newMoveSpeed)
{
  if (!(newMoveSpeed > 0.0f)) {
    throw exc::scene::InvalidSceneArgumentError("Camera move speed must be positive");
  }
  moveSpeed = newMoveSpeed;
}

void FreeCameraController::setMouseSensitivity(float newMouseSensitivity)
{
  if (!(newMouseSensitivity > 0.0f)) {
    throw exc::scene::InvalidSceneArgumentError("Camera mouse sensitivity must be positive");
  }
  mouseSensitivity = newMouseSensitivity;
}

void FreeCameraController::setYawPitch(float newYaw, float newPitch)
{
  yaw = newYaw;
  pitch = clampPitch(newPitch);
}
