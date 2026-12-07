#include "Chunk.h"

#include <algorithm>
#include <cassert>

namespace gm {

const Voxel& Chunk::GetVoxel(const glm::ivec3& localPos) const {
  assert(localPos.x >= 0 && localPos.x < kLength);
  assert(localPos.y >= 0 && localPos.y < kLength);
  assert(localPos.z >= 0 && localPos.z < kLength);

  return voxels_[ArrayIndex(localPos)];
}

}  // namespace gm