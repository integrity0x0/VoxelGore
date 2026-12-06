#pragma once

#include <glm/glm.hpp>
#include <vector>

#include "../voxel/BlockManager.h"
#include "../voxel/ChunkStorage.h"
#include "BlockLightTable.h"
#include "Channel.h"
#include "ChannelRegistry.h"
#include "LightChunkStorage.h"

namespace gm {

class Lighting {
 public:
  Lighting(const ChunkStorage& chunks, const BlockManager& blocks)
      : chunks_(&chunks), blocks_(&blocks), light_(chunks.GetSize(), chunks.GetMin()) {
    Rebuild();
  }

  Lighting(const Lighting&) = delete;
  Lighting& operator=(const Lighting&) = delete;

  void Rebuild() {
    table_.Build(blocks_, registry_);

    while (channels_.size() < registry_.GetSize()) {
      const ChannelId id = static_cast<ChannelId>(channels_.size());
      channels_.emplace_back(id, registry_.Get(id).decay, light_, *chunks_, table_);
    }
  }

  void LightUp();

  void OnVoxelSet(const glm::ivec3& pos, const Voxel& voxel);

  [[nodiscard]] glm::vec4 GetColor(const glm::ivec3& pos) const;

  [[nodiscard]] Channel& sun() { return channels_[kSunId]; }

 private:
  std::reference_wrapper<const ChunkStorage> chunks_;
  std::reference_wrapper<const BlockManager> blocks_;

  ChannelRegistry registry_;
  BlockLightTable table_;
  LightChunkStorage light_;
  std::vector<Channel> channels_;
};

}  // namespace gm