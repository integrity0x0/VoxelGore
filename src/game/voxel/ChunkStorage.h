#pragma once

#include <memory>
#include <span>

#include "Chunk.h"
#include "../../util/RingIndexer.h"

namespace gm {
using ChunkStorage = std::vector<std::unique_ptr<Chunk>>;
}  // namespace gm
