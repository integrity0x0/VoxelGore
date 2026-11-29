#include "ChunkManager.h"

namespace gm {
ChunkManager::ChunkManager(const glm::uvec3& size) 
	: indexer_(size) {
  storage_.reserve(indexer_.GetVolume());
}
}  // namespace gm