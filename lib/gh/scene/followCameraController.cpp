#include <gh/scene.hpp>

#include <algorithm>
#include <cmath>

#include <gh/exceptions.hpp>
#include <gh/helpers/managers.hpp>

namespace
{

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

float clampDistance(float distance, float minDistance, float maxDistance)
{
  return std::min(maxDistance, std::max(minDistance, distance));
}

} // namespace

FollowCameraController::FollowCameraController(const RigidNode& targetNode, float initialDistance)
  : target(&targetNode)
{
  setDistance(initialDistance);
}

void FollowCameraController::update(Camera& camera, managers::Window& window)
{
  const Vec2 cursorDelta = window.consumeCursorDelta();
  const float scrollDelta = window.consumeScrollDelta();

  if (scrollDelta != 0.0f) {
    distance *= std::pow(zoomFactor, scrollDelta);
    distance = clampDistance(distance, minDistance, maxDistance);
  }
  if (!window.isCursorCaptured()
      && window.isMouseButtonDown(GLFW_MOUSE_BUTTON_LEFT)) {
    yaw -= cursorDelta.x * mouseSensitivity;
    // Dragging down raises the orbit camera (the view tilts down).
    pitch = clampPitch(pitch + cursorDelta.y * mouseSensitivity);
  }

  const Mat4 nodeWorld = target->getWorldMatrix();
  const Quat nodeRotation = Quat::fromRotationMatrix(nodeWorld);
  const float cosPitch = std::cos(pitch);
  const Vec3 offset{
    distance * cosPitch * std::cos(yaw),
    distance * cosPitch * std::sin(yaw),
    distance * std::sin(pitch)
  };

  const Vec3 forward = normalize(-offset);
  const Vec3 right = normalize(cross(forward, { 0.0f, 0.0f, 1.0f }));
  const Vec3 up = cross(right, forward);

  Mat4 localRotation{};
  localRotation.elements[0] = right.x;
  localRotation.elements[1] = right.y;
  localRotation.elements[2] = right.z;
  localRotation.elements[4] = up.x;
  localRotation.elements[5] = up.y;
  localRotation.elements[6] = up.z;
  localRotation.elements[8] = -forward.x;
  localRotation.elements[9] = -forward.y;
  localRotation.elements[10] = -forward.z;

  const Quat localOrientation = Quat::fromRotationMatrix(localRotation);
  camera.setPosition(transformPoint(nodeWorld, offset));
  camera.setRotation(nodeRotation * localOrientation);
}

void FollowCameraController::setDistance(float newDistance)
{
  if (!(newDistance > 0.0f)) {
    throw exc::scene::InvalidSceneArgumentError("Follow camera distance must be positive");
  }
  distance = clampDistance(newDistance, minDistance, maxDistance);
}

void FollowCameraController::setYawPitch(float newYaw, float newPitch)
{
  yaw = newYaw;
  pitch = clampPitch(newPitch);
}

void FollowCameraController::setMouseSensitivity(float newSensitivity)
{
  if (!(newSensitivity > 0.0f)) {
    throw exc::scene::InvalidSceneArgumentError(
      "Camera mouse sensitivity must be positive"
    );
  }
  mouseSensitivity = newSensitivity;
}
