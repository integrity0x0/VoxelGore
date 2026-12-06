#pragma once

#include <cstdint>

#include "BlockManager.h"
#include "Chunk.h"

namespace gm {

class ChunkGenerator {
 public:
  explicit ChunkGenerator(BlockManager& blocks);

  void GenerateChunk(Chunk& chunk) const;

 private:
  struct Ids {
    uint16_t air = 0;
    uint16_t grass = 0;
    uint16_t dirt = 0;
    uint16_t stone = 0;
    uint16_t sand = 0;
    uint16_t ice = 0;
    uint16_t glass = 0;
    uint16_t tnt = 0;
    uint16_t luckyblock = 0;
    uint16_t seaLantern = 0;
    uint16_t redLamp = 0;
  };

  [[nodiscard]] static float HeightNoise(int32_t worldX, int32_t worldZ);
  [[nodiscard]] static float DetailNoise(int32_t worldX, int32_t worldZ);
  [[nodiscard]] static uint32_t Hash(int32_t x, int32_t y, int32_t z);

 private:
  Ids ids_;
  int seaLevel_ = 12;
};

}  // namespace gm