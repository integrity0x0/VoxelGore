#include "ChunkManager.h"

namespace gm {

ChunkManager::ChunkManager(BlockManager& blocks, const glm::uvec3& size) 
	: blocks_(blocks), chunks_(size), loader_(), generator_(blocks) {
  
}
}  // namespace gm