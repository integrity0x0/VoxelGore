#pragma once

#include <span>
#include <stdint.h>
#include <optional>
#include <array>
#include <glm/glm.hpp>

#include "IBox.h"

namespace util {
class RingWindow {
 public:
  struct Delta {
    [[nodiscard]] bool IsEmpty() const { return removedCount == 0 && addedCount == 0; }
    std::array<IBox, 6> added;
    std::array<IBox, 6> removed;
    size_t removedCount = 0;
    size_t addedCount = 0;
  };

  RingWindow(const glm::uvec3& size, const glm::ivec3& origin = {});

  [[nodiscard]] Delta MoveTo(const glm::ivec3& newOrigin);

  [[nodiscard]] Delta Resize(const glm::uvec3& newSize);

  [[nodiscard]] const glm::ivec3& GetOrigin() const { return origin_; }
  [[nodiscard]] const glm::uvec3& GetSize() const { return size_; }
  [[nodiscard]] const glm::uvec3& GetCapacity() const { return capacity_; }
  [[nodiscard]] const glm::uvec3& GetMask() const { return mask_; }

  IBox MakeBox() const { 
    glm::ivec3 half = glm::ivec3(size_) / 2;
    return {origin_ - half, origin_ + half}; 
  }

  [[nodiscard]] size_t GetVolume() const {
    return static_cast<size_t>(size_.x * size_.y * size_.z);
  }

  [[nodiscard]] glm::uvec3 SlotCoord(const glm::ivec3& coord) const {
    return glm::uvec3(coord) & mask_;
  }

  [[nodiscard]] size_t SlotIndex(const glm::uvec3& slot) const {
    return (static_cast<size_t>(slot.z) * capacity_.y + slot.y) * capacity_.x + slot.x;
  }

  [[nodiscard]] size_t SlotIndex(const glm::ivec3& coord) const {
    return SlotIndex(SlotCoord(coord));
  }
   
  [[nodiscard]] std::optional<glm::ivec3> CoordOfSlot(const glm::uvec3& slot) const {
    glm::ivec3 half = glm::ivec3(size_) / 2;
    glm::ivec3 lo = origin_ - half;

    glm::uvec3 d = (slot - glm::uvec3(lo)) & mask_;
    if (!glm::all(glm::lessThan(d, size_))) {
      return std::nullopt;
    }
    return lo + glm::ivec3(d);
  }

  [[nodiscard]] bool Contains(const glm::ivec3& c) const {
    const glm::ivec3 half = glm::ivec3(size_) / 2;
    const glm::ivec3 d = c - origin_;
    return static_cast<uint32_t>(d.x + half.x) < size_.x &&
           static_cast<uint32_t>(d.y + half.y) < size_.y &&
           static_cast<uint32_t>(d.z + half.z) < size_.z;
  }

 private:
  glm::uvec3 size_;
  glm::uvec3 capacity_;
  glm::uvec3 mask_;

  glm::ivec3 origin_;

  friend class RingWindow::Delta;
};
}  // namespace util
