#pragma once

#include <vector>
#include <stdint.h>
#include <optional>
#include <glm/glm.hpp>

namespace util {
class RingIndexer {
 public:
  RingIndexer(const glm::uvec3& size, const glm::ivec3& origin = {});

  void Recenter(const glm::ivec3& origin, std::vector<glm::ivec3>& removed,
                std::vector<glm::ivec3>& added);

  [[nodiscard]] const glm::ivec3& GetOrigin() const { return origin_; }
  [[nodiscard]] const glm::uvec3& GetSize() const { return size_; }
  [[nodiscard]] const glm::uvec3& GetCapacity() const { return capacity_; }
  [[nodiscard]] const glm::uvec3& GetMask() const { return mask_; }

  size_t GetVolume() const {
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
    glm::uvec3 d = (slot - glm::uvec3(origin_)) & mask_;
    if (!glm::all(glm::lessThan(d, size_))) return std::nullopt;
    return origin_ + glm::ivec3(d);
  }

  [[nodiscard]] size_t GetSlotCount() const {
    return static_cast<size_t>(capacity_.x) * capacity_.y * capacity_.z;
  }

 private:
  glm::uvec3 size_;
  glm::uvec3 capacity_;
  glm::uvec3 mask_;

  glm::ivec3 origin_;
};
}  // namespace util
