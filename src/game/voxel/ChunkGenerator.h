#pragma once

#include <cstdint>

#include "BlockManager.h"
#include "Chunk.h"

namespace gm {

class ChunkGenerator {
 public:
  explicit ChunkGenerator(BlockManager& blocks);

  void GenerateChunk(const glm::ivec3& chunkPos, Chunk& chunk) const;

 private:
  struct Ids {
    uint16_t air;
    uint16_t grass;
    uint16_t dirt;
    uint16_t stone;
    uint16_t sand;
    uint16_t ice;
    uint16_t snow;
    uint16_t glass;
    uint16_t tnt;
    uint16_t seaLantern;
    uint16_t redLamp;
  };

  static float HeightNoise(int32_t worldX, int32_t worldZ);
  static float DetailNoise(int32_t worldX, int32_t worldZ);
  static float MountainNoise(int32_t worldX, int32_t worldZ);

  static uint32_t Hash(int32_t x, int32_t y, int32_t z);

  Ids ids_;

  int32_t seaLevel_ = 12;
};

}  // namespace gm
