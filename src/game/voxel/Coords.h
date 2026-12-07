#pragma once

#include <glm/glm.hpp>

namespace gm::coords {

inline constexpr int kChunkBits = 5;
inline constexpr int kChunkLength = 1 << kChunkBits;
inline constexpr int kChunkMask = kChunkLength - 1;

[[nodiscard]] inline glm::ivec3 ToChunk(const glm::ivec3& worldPos) {
  return worldPos >> kChunkBits;
}

[[nodiscard]] inline glm::ivec3 ToLocal(const glm::ivec3& worldPos) {
  return worldPos & kChunkMask; 
}

[[nodiscard]] inline glm::ivec3 ToWorld(const glm::ivec3& chunkPos,
                                        const glm::ivec3& localPos = glm::ivec3(0)) {
  return (chunkPos << kChunkBits) + localPos;
}

}  // namespace gm::coords