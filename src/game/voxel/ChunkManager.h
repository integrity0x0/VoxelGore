#pragma once

#include "WorldGenerator.h"
#include "ChunkLoader.h"
#include "ChunkStorage.h"

namespace gm {
class ChunkManager {
 public:
  ChunkManager(BlockManager& blocks, const glm::uvec3& size);
 private:
  std::reference_wrapper<BlockManager> blocks_;
  ChunkStorage chunks_;
  ChunkLoader loader_;
  WorldGenerator generator_;
};
}  // namespace gm
