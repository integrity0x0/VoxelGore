#pragma once

#include <vector>
#include <memory>

#include "LightChunk.h"

namespace gm {
struct LightChunkSet {
  std::vector<std::unique_ptr<LightChunk>> chunks;

  bool SetLight(const glm::uvec3& localPos, uint32_t channel, uint8_t level) {
    if (LightChunk* chunk = chunks[channel].get()) {
      chunk->Set(localPos, level);
      return true;
    }
    return false;
  }

  uint8_t GetLight(const glm::uvec3& localPos, uint32_t channel) const {
    if (LightChunk* chunk = chunks[channel].get()) {
      return chunk->Get(localPos);
    }
    return 0;
  }
};
}  // namespace gm