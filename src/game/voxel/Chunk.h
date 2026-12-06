#pragma once

#include <array>
#include <glm/glm.hpp>

#include "Coords.h"
#include "Voxel.h"

namespace gm {

class Chunk {
 public:
  static constexpr size_t kLength = coords::kChunkLength;
  static constexpr size_t kVolume = kLength * kLength * kLength;

  Chunk() = default;

  [[nodiscard]] const Voxel& GetVoxel(const glm::ivec3& localPos) const;

  void SetVoxel(const glm::ivec3& localPos, const Voxel& voxel) {
    if (static_cast<uint32_t>(localPos.x) >= kLength ||
        static_cast<uint32_t>(localPos.y) >= kLength ||
        static_cast<uint32_t>(localPos.z) >= kLength) {
      return;
    }

    const size_t voxelIndex = ArrayIndex(localPos);

    const bool wasEmpty = voxels_[voxelIndex].id == 0;
    const bool isEmpty = voxel.id == 0;

    if (wasEmpty && !isEmpty) {
      ++nonEmptyCount_;
    } else if (!wasEmpty && isEmpty) {
      --nonEmptyCount_;
    }

    voxels_[voxelIndex] = voxel;
  }

  void Clear() {
    voxels_.fill(Voxel{});
    nonEmptyCount_ = 0;
  }

  [[nodiscard]] bool IsEmpty() const { return nonEmptyCount_ == 0; }

 private:
  static size_t ArrayIndex(const glm::ivec3& localPos) {
    return static_cast<size_t>((localPos.x * kLength + localPos.y) * kLength + localPos.z);
  }

 private:
  std::array<Voxel, kVolume> voxels_{};
  size_t nonEmptyCount_ = 0;
};

}  // namespace gm