#pragma once

#include "ChunkStorage.h"

namespace gm {
class ChunkManager {
 public:
  ChunkManager(const glm::uvec3& size);
 private:
  util::RingIndexer indexer_;
  ChunkStorage storage_;
};
}  // namespace gm
