#pragma once

#include <vector>
#include <memory>

#include "ChannelDefinition.h"
#include "LightChunk.h"

namespace gm {
struct LightChunkSet {
  std::vector<std::unique_ptr<LightChunk>> chunks;

  void SetLight(const glm::uvec3& localPos, ChannelId channel, uint8_t value) {
    if (channel == kInvalidChannel) return;
    if (channel >= chunks.size()) chunks.resize(channel + 1);
    
    auto& chunk = chunks[channel];

    if (!chunk) chunk = std::make_unique<LightChunk>(localPos);

    chunk->Set(localPos, value);
  }

  [[nodiscard]] uint8_t GetLight(const glm::uvec3& localPos, uint32_t channel) const {
    if (channel >= chunks.size()) return 0;
    const LightChunk* chunk = chunks[channel].get();
    return chunk ? chunk->Get(localPos) : 0;
  }
};
}  // namespace gm