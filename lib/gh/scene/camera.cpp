#include <gh/scene.hpp>

#include <gh/exceptions.hpp>

namespace
{

constexpr float PI = 3.14159265358979323846f;

} // namespace

Camera::Camera()
{
  updateProjection();
}

void Camera::updateProjection()
{
  projection = Mat4::perspective(fovY, aspect, nearPlane, farPlane);
}

void Camera::setPerspective(
  float newFovY,
  float newAspect,
  float newNearPlane,
  float newFarPlane
)
{
  if (!(newFovY > 0.0f && newFovY < PI)) {
    throw exc::scene::InvalidSceneArgumentError(
      "Camera field of view must be in (0, pi) radians"
    );
  }
  if (!(newAspect > 0.0f)) {
    throw exc::scene::InvalidSceneArgumentError("Camera aspect ratio must be positive");
  }
  if (!(newNearPlane > 0.0f)) {
    throw exc::scene::InvalidSceneArgumentError("Camera near plane must be positive");
  }
  if (!(newFarPlane > newNearPlane)) {
    throw exc::scene::InvalidSceneArgumentError(
      "Camera far plane must be farther than the near plane"
    );
  }
  fovY = newFovY;
  aspect = newAspect;
  nearPlane = newNearPlane;
  farPlane = newFarPlane;
  updateProjection();
}

void Camera::setAspect(float newAspect)
{
  if (!(newAspect > 0.0f)) {
    throw exc::scene::InvalidSceneArgumentError("Camera aspect ratio must be positive");
  }
  aspect = newAspect;
  updateProjection();
}

void Camera::lookAt(const Vec3& eye, const Vec3& target, const Vec3& up)
{
  const Vec3 forward = normalize(target - eye);
  if (length(forward) == 0.0f) {
    throw exc::scene::InvalidSceneArgumentError(
      "Camera lookAt requires eye and target to be different points"
    );
  }
  if (length(cross(forward, up)) == 0.0f) {
    throw exc::scene::InvalidSceneArgumentError(
      "Camera lookAt requires an up vector that is not parallel to the view direction"
    );
  }
  view = Mat4::lookAt(eye, target, up);
}

void Camera::setView(const Mat4& newView)
{
  view = newView;
}

const Mat4& Camera::getView() const
{
  return view;
}

const Mat4& Camera::getProjection() const
{
  return projection;
}

Mat4 Camera::getViewProjection() const
{
  return projection * view;
}
