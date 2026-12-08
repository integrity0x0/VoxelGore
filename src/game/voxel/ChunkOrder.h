#pragma once

#include <vector>
#include <algorithm>
#include <glm/glm.hpp>

namespace gm {

class ChunkOrder {
 public:
  explicit ChunkOrder(const glm::uvec3& windowSize) {
    glm::ivec3 size(windowSize);
    glm::ivec3 lo(-(size.x / 2), -(size.y - 1), -(size.z / 2));
    glm::ivec3 hi(size.x - size.x / 2, size.y, size.z - size.z / 2);

    for (int32_t z = lo.z; z < hi.z; ++z)
      for (int32_t y = lo.y; y < hi.y; ++y)
        for (int32_t x = lo.x; x < hi.x; ++x) offsets_.emplace_back(x, y, z);

    std::sort(offsets_.begin(), offsets_.end(), Closer);
  }

  [[nodiscard]] const std::vector<glm::ivec3>& GetOffsets() const { return offsets_; }

  [[nodiscard]] static bool IsAhead(const glm::ivec3& offset, const glm::vec2& forward) {
    if (std::abs(offset.x) <= 1 && std::abs(offset.z) <= 1) return true;
    glm::vec2 flat(offset.x, offset.z);
    return glm::dot(flat, forward) >= 0.5f * glm::length(flat);
  }

 private:
  static bool Closer(const glm::ivec3& a, const glm::ivec3& b) {
    return a.x * a.x + a.y * a.y + a.z * a.z < b.x * b.x + b.y * b.y + b.z * b.z;
  }

  std::vector<glm::ivec3> offsets_;
};

}  // namespace gm