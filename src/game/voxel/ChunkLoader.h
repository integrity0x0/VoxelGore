#pragma once

#include "WorldGenerator.h"
#include "ChunkStorage.h"
#include "../lighting/Lighting.h"

namespace gm {
class ChunkLoader {
 public:
  ChunkLoader(BlockManager& blocks, Lighting& lighting);

  void LoadColumn(ChunkStorage storage);
 private:
  std::reference_wrapper<Lighting> lighting_;
  WorldGenerator generator_;
};
}  // namespace gm
