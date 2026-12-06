#pragma once

#include <array>
#include <cstdint>
#include <glm/glm.hpp>
#include <optional>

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

  explicit RingWindow(const glm::uvec3& size, const glm::ivec3& min = {});

  [[nodiscard]] static glm::ivec3 MinFromCenter(const glm::ivec3& center, const glm::uvec3& size) {
    return center - glm::ivec3(size) / 2;
  }

  [[nodiscard]] Delta MoveTo(const glm::ivec3& newMin);

  [[nodiscard]] Delta Resize(const glm::uvec3& newSize, const glm::ivec3& newMin);

  [[nodiscard]] const glm::ivec3& GetMin() const { return min_; }
  [[nodiscard]] glm::ivec3 GetCenter() const { return min_ + glm::ivec3(size_) / 2; }
  [[nodiscard]] const glm::uvec3& GetSize() const { return size_; }
  [[nodiscard]] const glm::uvec3& GetCapacity() const { return capacity_; }
  [[nodiscard]] const glm::uvec3& GetMask() const { return mask_; }

  [[nodiscard]] IBox MakeBox() const { return {min_, min_ + glm::ivec3(size_)}; }

  [[nodiscard]] size_t GetVolume() const {
    return static_cast<size_t>(size_.x) * size_.y * size_.z;
  }

  [[nodiscard]] size_t GetSlotCount() const {
    return static_cast<size_t>(capacity_.x) * capacity_.y * capacity_.z;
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
    const glm::uvec3 d = (slot - glm::uvec3(min_)) & mask_;
    if (!glm::all(glm::lessThan(d, size_))) {
      return std::nullopt;
    }
    return min_ + glm::ivec3(d);
  }

  [[nodiscard]] bool Contains(const glm::ivec3& c) const {
    const glm::ivec3 d = c - min_;
    return static_cast<uint32_t>(d.x) < size_.x && static_cast<uint32_t>(d.y) < size_.y &&
           static_cast<uint32_t>(d.z) < size_.z;
  }

 private:
  glm::uvec3 size_;
  glm::uvec3 capacity_;
  glm::uvec3 mask_;
  glm::ivec3 min_;
};
}  // namespace util