#pragma once

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace core {

class Camera {
 public:
  void Rotate(float dx, float dy, float sensitivity = 0.1f) {
    yaw_ += dx * sensitivity;
    pitch_ = glm::clamp(pitch_ - dy * sensitivity, -89.0f, 89.0f);
    UpdateBasis();
  }

  void Move(float forwardAxis, float rightAxis, float speed, float dt) {
    pos_ += (forward_ * forwardAxis + right_ * rightAxis) * speed * dt;
    viewDirty_ = true;
  }

  void SetPos(const glm::vec3& pos) {
    pos_ = pos;
    viewDirty_ = true;
  }

  [[nodiscard]] const glm::vec3& GetPos() const { return pos_; }

  [[nodiscard]] const glm::vec3& GetForward() const { return forward_; }

  [[nodiscard]] const glm::vec3& GetRight() const { return right_; }

  [[nodiscard]] const glm::vec3& GetUp() const { return up_; }

  [[nodiscard]] float GetYaw() const { return yaw_; }
  [[nodiscard]] float GetPitch() const { return pitch_; }

  void SetRoll(float radians) {
    roll_ = radians;
    viewDirty_ = true;
  }

  void LookAt(const glm::vec3& eye, const glm::vec3& target) {
    pos_ = eye;
    const glm::vec3 dir = glm::normalize(target - eye);
    pitch_ = glm::degrees(asinf(dir.y));
    yaw_ = glm::degrees(atan2f(dir.z, dir.x));
    UpdateBasis();
  }

  [[nodiscard]] const glm::mat4& GetView() const {
    if (viewDirty_) UpdateView();
    return view_;
  }

 private:
  void UpdateView() const;

  void UpdateBasis() {
    const float yaw = glm::radians(yaw_);
    const float pitch = glm::radians(pitch_);
    forward_ =
        glm::normalize(glm::vec3(cosf(yaw) * cosf(pitch), sinf(pitch), sinf(yaw) * cosf(pitch)));
    right_ = glm::normalize(glm::cross(forward_, up_));
    viewDirty_ = true;
  }

 private:
  glm::vec3 pos_ = {0.0f, 1.0f, -3.0f};
  glm::vec3 up_ = {0.0f, 1.0f, 0.0f};
  float yaw_ = 0.0f;
  float pitch_ = 0.0f;
  float roll_ = 0.0f;
  glm::vec3 forward_ = {1.0f, 0.0f, 0.0f};
  glm::vec3 right_ = {0.0f, 0.0f, 1.0f};
  mutable glm::mat4 view_ = glm::mat4(1.0f);
  mutable bool viewDirty_ = true;
};

}  // namespace core