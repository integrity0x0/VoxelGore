#include "ChunkLoader.h"

namespace gm {
ChunkLoader::ChunkLoader(BlockManager& blocks, Lighting& lighting) 
    : lighting_(lighting), generator_(blocks) {}
  
}  // namespace gm