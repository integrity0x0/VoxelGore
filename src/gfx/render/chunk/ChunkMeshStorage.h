#pragma once

#include <unordered_map>

#include "../../../game/voxel/ChunkManager.h"
#include "../../../util/hashers.h"
#include "../../common/mesh/Mesh.h"
#include "../../common/mesh/TranslucentMesh.h"

namespace gfx {
struct ChunkMeshSet {
  Mesh solid, cutout;
  TranslucentMesh translucent;
};

using ChunkMeshStorage = util::RingGrid<std::unique_ptr<ChunkMeshSet>>;
}  // namespace gfx