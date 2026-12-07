#pragma once

#include <functional>
#include <glm/glm.hpp>
#include <vector>

#include "../../util/Deadline.h"
#include "../voxel/BlockManager.h"
#include "../voxel/ChunkModifications.h"
#include "../voxel/ChunkStorage.h"
#include "BlockLightTable.h"
#include "Channel.h"
#include "ChannelRegistry.h"
#include "LightChunkStorage.h"

namespace gm {

class Lighting {
 public:
  static constexpr int32_t kRatio = static_cast<int32_t>(Chunk::kLength / LightChunk::kLength);

  Lighting(const ChunkStorage& chunks, const BlockManager& blocks,
           ChunkModifications& modifications)
      : chunks_(chunks),
        blocks_(blocks),
        light_(chunks.GetSize() * static_cast<uint32_t>(kRatio), chunks.GetMin() * kRatio,
               modifications) {
    Rebuild();
  }

  Lighting(const Lighting&) = delete;
  Lighting& operator=(const Lighting&) = delete;

  void Rebuild() {
    table_.Build(blocks_, registry_);

    while (channels_.size() < registry_.GetSize()) {
      ChannelId id = static_cast<ChannelId>(channels_.size());
      channels_.emplace_back(id, registry_.Get(id).decay, light_, chunks_.get(), table_);
    }
  }

  void LightUp();

  void LightUpColumn(const glm::ivec2& column);

  bool Update(const util::Deadline& deadline);

  [[nodiscard]] bool IsIdle() const;

  void SyncWindow() { static_cast<void>(light_.MoveTo(chunks_.get().GetMin() * kRatio)); }

  void OnVoxelSet(const glm::ivec3& pos, const Voxel& voxel);

  [[nodiscard]] glm::vec4 GetColor(const glm::ivec3& pos) const;

  [[nodiscard]] Channel& sun() { return channels_[kSunId]; }

 private:
  void SeedColumns(glm::ivec2 minXZ, glm::ivec2 maxXZ);

  std::reference_wrapper<const ChunkStorage> chunks_;
  std::reference_wrapper<const BlockManager> blocks_;

  ChannelRegistry registry_;
  BlockLightTable table_;
  LightChunkStorage light_;
  std::vector<Channel> channels_;
};

}  // namespace gm