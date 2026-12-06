#pragma once

#include <stdint.h>
#include <array>
#include <glm/glm.hpp>

namespace gm {

class LightChunk {
 public:
  explicit LightChunk(const glm::ivec3& pos) : pos_(pos) { data_.fill(0); }

  static constexpr size_t kLengthBits = 4;
  static constexpr size_t kLength = 1 << kLengthBits;
  static constexpr size_t kVolume = kLength * kLength * kLength;
  static constexpr size_t kMask = kLength - 1;
  [[nodiscard]] uint8_t Get(const glm::ivec3& localPos) const;

  void Set(const glm::ivec3& localPos, uint8_t value);

  [[nodiscard]] const std::array<uint8_t, kVolume / 2ull>& GetData() const {
    return data_;
  }

  [[nodiscard]] static size_t ArrayIndex(const glm::ivec3& localPos);

  [[nodiscard]] const glm::ivec3& GetPos() const { return pos_; }

 private:
  std::array<uint8_t, kVolume / 2ull> data_;
  glm::ivec3 pos_;
};
}  // namespace gm
