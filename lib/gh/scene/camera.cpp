#include <gh/scene.hpp>

#include <gh/exceptions.hpp>

namespace
{

constexpr float PI = 3.14159265358979323846f;

} // namespace

Camera::Camera()
{
  updateProjection();
  updateView();
}

void Camera::updateProjection()
{
  projection = Mat4::perspective(fovY, aspect, nearPlane, farPlane);
}

void Camera::updateView()
{
  view = Mat4::rotation(conjugate(rotation)) * Mat4::translation(-position);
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

  const Vec3 right = normalize(cross(forward, up));
  const Vec3 trueUp = cross(right, forward);

  Mat4 rotationMatrix{};
  rotationMatrix.elements[0] = right.x;
  rotationMatrix.elements[1] = right.y;
  rotationMatrix.elements[2] = right.z;
  rotationMatrix.elements[4] = trueUp.x;
  rotationMatrix.elements[5] = trueUp.y;
  rotationMatrix.elements[6] = trueUp.z;
  rotationMatrix.elements[8] = -forward.x;
  rotationMatrix.elements[9] = -forward.y;
  rotationMatrix.elements[10] = -forward.z;

  position = eye;
  rotation = Quat::fromRotationMatrix(rotationMatrix);
  updateView();
}

void Camera::setView(const Mat4& newView)
{
  const Quat viewRotation = Quat::fromRotationMatrix(newView);
  rotation = conjugate(viewRotation);
  const Vec3 translation{
    newView.elements[12],
    newView.elements[13],
    newView.elements[14]
  };
  position = -rotate(rotation, translation);
  updateView();
}

void Camera::setPosition(const Vec3& newPosition)
{
  position = newPosition;
  updateView();
}

void Camera::setRotation(const Quat& newRotation)
{
  rotation = normalize(newRotation);
  updateView();
}

void Camera::setRotation(const Vec3& eulerRadians)
{
  rotation = Quat::fromEuler(eulerRadians);
  updateView();
}

void Camera::setRotation(const Mat4& rotationMatrix)
{
  rotation = Quat::fromRotationMatrix(rotationMatrix);
  updateView();
}

const Vec3& Camera::getPosition() const
{
  return position;
}

const Quat& Camera::getRotation() const
{
  return rotation;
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
