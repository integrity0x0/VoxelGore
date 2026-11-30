#pragma once

#include <cassert>
#include <glm/glm.hpp>
#include <memory>
#include <utility>
#include <vector>

#include "../../util/RingGrid.h"
#include "Chunk.h"

namespace gm {
using ChunkStorage = util::RingGrid<std::unique_ptr<Chunk>>;
}  // namespace gm