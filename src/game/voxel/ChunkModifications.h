#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <unordered_set>

#include "../../util/hashers.h"
#include "Coords.h"

namespace gm {
class ChunkModifications {
 public:
  using Set = std::unordered_set<glm::ivec3, util::IVec3Hash>;

  void MarkChunk(const glm::ivec3& chunkPos) { dirty_.insert(chunkPos); }

  void MarkAround(const glm::ivec3& worldPos) {
    const glm::ivec3 chunk = coords::ToChunk(worldPos);
    const glm::ivec3 local = coords::ToLocal(worldPos);

    glm::ivec3 lo(0);
    glm::ivec3 hi(0);
    for (int i = 0; i < 3; ++i) {
      if (local[i] == 0) lo[i] = -1;
      if (local[i] == coords::kChunkMask) hi[i] = 1;
    }

    bool inner = lo == hi;
    if (inner && hasLastInner_ && chunk == lastInner_) return;

    for (int z = lo.z; z <= hi.z; ++z) {
      for (int y = lo.y; y <= hi.y; ++y) {
        for (int x = lo.x; x <= hi.x; ++x) {
          dirty_.insert(chunk + glm::ivec3(x, y, z));
        }
      }
    }

    if (inner) {
      lastInner_ = chunk;
      hasLastInner_ = true;
    }
  }

  [[nodiscard]] const Set& GetDirty() const { return dirty_; }
  [[nodiscard]] bool IsEmpty() const { return dirty_.empty(); }

  void Erase(const glm::ivec3& chunkPos) {
    dirty_.erase(chunkPos);
    hasLastInner_ = false;
  }

  void Clear() {
    dirty_.clear();
    hasLastInner_ = false;
  }

 private:
  Set dirty_;
  glm::ivec3 lastInner_{0};
  bool hasLastInner_ = false;
};

}  // namespace gm