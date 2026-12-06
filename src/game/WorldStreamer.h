#pragma once

#include <functional>

#include "voxel/ChunkStorage.h"
#include "lighting/Lighting.h"
#include "voxel/ChunkGenerator.h"

namespace gm {
class WorldStreamer {
 public:
  static constexpr size_t kVisibleLen = 5;

  WorldStreamer(ChunkStorage& chunkStorage, Lighting& lighting, BlockManager& blockManager);

  void MoveCenterTo(const glm::ivec3 newOrigin);

 private:
  std::reference_wrapper<ChunkStorage> chunkStorage_;
  std::reference_wrapper<Lighting> lighting_;
  ChunkGenerator generator_;
};
}  // namespace gm
