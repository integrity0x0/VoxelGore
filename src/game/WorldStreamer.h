#pragma once

#include <cstdint>
#include <functional>
#include <glm/glm.hpp>
#include <vector>

#include "../util/Deadline.h"
#include "../util/RingGrid.h"
#include "lighting/Lighting.h"
#include "voxel/BlockManager.h"
#include "voxel/ChunkGenerator.h"
#include "voxel/ChunkModifications.h"
#include "voxel/ChunkStorage.h"

namespace gm {

class WorldStreamer {
 public:
  WorldStreamer(ChunkStorage& chunkStorage, Lighting& lighting, ChunkModifications& modifications,
                BlockManager& blockManager);

  void MoveCenterTo(const glm::ivec3& centerChunk);

  bool Update(const util::Deadline& deadline);

  [[nodiscard]] bool IsMeshable(const glm::ivec3& chunkPos) const;

  static constexpr int32_t kMargin = 2;

 private:
  enum class Stage : uint8_t { Empty, Generated, Lit, Meshed };
  using Columns = util::RingGrid<Stage>;

  [[nodiscard]] static glm::ivec3 ColumnKey(const glm::ivec2& column) {
    return {column.x, 0, column.y};
  }

  bool GenerateColumn(glm::ivec2 column, const util::Deadline& deadline);
  [[nodiscard]] bool NeighboursAtLeast(glm::ivec2 column, Stage required) const;
  void MarkColumnDirty(glm::ivec2 column);

  std::reference_wrapper<ChunkStorage> chunkStorage_;
  std::reference_wrapper<Lighting> lighting_;
  std::reference_wrapper<ChunkModifications> modifications_;
  ChunkGenerator generator_;

  Columns columns_;
  std::vector<glm::ivec2> order_;
};

}  // namespace gm
