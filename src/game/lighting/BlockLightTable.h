#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "../voxel/BlockManager.h"
#include "ChannelRegistry.h"

namespace gm {

struct BlockLightInfo {
  ChannelId channel = kInvalidChannel;
  uint8_t level = 0;
  bool passesLight = false;

  [[nodiscard]] bool Emits() const { return level > 0 && channel != kInvalidChannel; }
};

class BlockLightTable {
 public:
  void Build(const BlockManager& blocks, ChannelRegistry& channels);

  [[nodiscard]] const BlockLightInfo& Get(uint16_t blockId) const {
    return blockId < infos_.size() ? infos_[blockId] : kUnknown;
  }

  [[nodiscard]] size_t GetSize() const { return infos_.size(); }

 private:
  static constexpr BlockLightInfo kUnknown{};

  std::vector<BlockLightInfo> infos_;
};

}  // namespace gm