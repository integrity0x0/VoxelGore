#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <queue>

#include "../../util/Deadline.h"
#include "../voxel/ChunkStorage.h"
#include "BlockLightTable.h"
#include "ChannelDefinition.h"
#include "LightChunkStorage.h"

namespace gm {

class Channel {
 public:
  Channel(ChannelId id, uint8_t decay, LightChunkStorage& light, const ChunkStorage& chunks,
          const BlockLightTable& table)
      : id_(id), decay_(decay), light_(&light), chunks_(&chunks), table_(&table) {}

  void Spread(const glm::ivec3& pos, uint8_t level);

  void Spread(const glm::ivec3& pos);

  void Remove(const glm::ivec3& pos);

  bool Update(const util::Deadline& deadline);

  void Update() { static_cast<void>(Update(util::Deadline::Infinite())); }

  [[nodiscard]] bool IsIdle() const { return removeQueue_.empty() && spreadQueue_.empty(); }

  [[nodiscard]] uint8_t GetLight(const glm::ivec3& pos) const { return light_->GetLight(pos, id_); }

  [[nodiscard]] ChannelId id() const { return id_; }

 private:
  struct Node {
    glm::ivec3 pos;
    uint8_t level;
  };

  bool ProcessRemoveQueue(const util::Deadline& deadline);

  bool ProcessSpreadQueue(const util::Deadline& deadline);

  ChannelId id_;
  uint8_t decay_;
  LightChunkStorage* light_;
  const ChunkStorage* chunks_;
  const BlockLightTable* table_;

  std::queue<Node> removeQueue_;
  std::queue<Node> spreadQueue_;
};

}  // namespace gm