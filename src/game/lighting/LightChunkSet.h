#pragma once

#include <vector>
#include <memory>

#include "LightChunk.h"

namespace gm {
struct LightChunkSet {
  std::vector<std::unique_ptr<LightChunk>> chunks;
};
}  // namespace gm