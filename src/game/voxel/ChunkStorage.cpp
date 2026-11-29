#include "ChunkStorage.h"

#include <memory>

namespace gm {
ChunkStorage::ChunkStorage(const glm::uvec3& size)
	: indexer_(size) {
  chunks_.reserve(indexer_.GetVolume());
}
}  // namespace gm