#include "BlockLightTable.h"

#include "../voxel/BlockManager.h"
#include "ChannelRegistry.h"

namespace gm {

void BlockLightTable::Build(const BlockManager& blocks, ChannelRegistry& channels) {
  infos_.assign(blocks.GetBlockCount(), BlockLightInfo{});

  for (size_t id = 0; id < infos_.size(); ++id) {
    const Block* block = blocks.GetBlock(static_cast<uint32_t>(id));
    if (block == nullptr) continue;

    BlockLightInfo& info = infos_[id];
    info.passesLight = block->isPassingLight();

    if (const auto& light = block->light()) {
      const ChannelId channel = channels.Require(light->channelId);
      if (channel != kInvalidChannel) {
        info.channel = channel;
        info.level = light->strength;
      }
    }
  }
}

}  // namespace gm