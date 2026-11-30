#pragma once

#include <array>
#include <glm/glm.hpp>

#include "Voxel.h"

namespace gm {

class Chunk {
 public:
  static constexpr size_t kLength = 32;
  static constexpr size_t kVolume = kLength * kLength * kLength;

  explicit Chunk(const glm::ivec3& pos);

  [[nodiscard]] const Voxel& GetVoxel(const glm::ivec3& localPos) const;

  void SetVoxel(const glm::ivec3& localPos, const Voxel& voxel) {
    if (localPos.x >= kLength || localPos.y >= kLength || localPos.z >= kLength) return;

    size_t voxelIndex = ArrayIndex(localPos);

    if (voxelIndex >= kVolume) return;

    bool wasEmpty = voxels_[voxelIndex].id == 0;
    bool isEmpty = voxel.id == 0;

    if (wasEmpty && !isEmpty) {
      ++nonEmptyCount_;
    } else if (!wasEmpty && isEmpty) {
      --nonEmptyCount_;
    }

    voxels_[voxelIndex] = voxel;
  }

  [[nodiscard]] glm::ivec3 GetPos() const { return pos_; }

  [[nodiscard]] bool IsEmpty() const { return nonEmptyCount_ == 0; }

 private:
  size_t ArrayIndex(const glm::ivec3& localPos) const {
    return static_cast<size_t>((localPos.x * kLength + localPos.y) * kLength + localPos.z);
  }

 private:
  std::array<Voxel, kVolume> voxels_;
  glm::ivec3 pos_;
  size_t nonEmptyCount_ = 0;
};

}  // namespace gm