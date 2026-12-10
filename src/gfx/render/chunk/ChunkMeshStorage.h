#pragma once

#include <unordered_map>

#include "../../common/mesh/Mesh.h"
#include "../../common/mesh/TranslucentMesh.h"

namespace gfx {
struct ChunkReveal {
  float t = 0.0f;
  bool enabled = true;
};

struct ChunkMeshSet {
  std::optional<Mesh> solid, cutout;
  std::optional<TranslucentMesh> translucent;
  ChunkReveal reveal = {};
};

using ChunkMeshStorage = util::RingGrid<std::unique_ptr<ChunkMeshSet>>;
}  // namespace gfx