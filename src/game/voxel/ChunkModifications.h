#pragma once

#include <unordered_set>
#include <glm/glm.hpp>

#include "../../util/hashers.h"

namespace gm {
struct ChunkModifications {
  std::unordered_set<glm::ivec3, util::IVec3Hash> modifiedChunks;
};
}  // namespace gm
