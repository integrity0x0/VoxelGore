#pragma once

#include <unordered_map>

#include "../../common/mesh/Mesh.h"
#include "../../common/mesh/TranslucentMesh.h"

namespace gfx {
struct ChunkMeshSet {
  std::optional<Mesh> solid, cutout;
  std::optional<TranslucentMesh> translucent;
};

using ChunkMeshStorage = util::RingGrid<std::unique_ptr<ChunkMeshSet>>;
}  // namespace gfx