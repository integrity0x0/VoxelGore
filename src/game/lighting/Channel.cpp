#include "Channel.h"

#include <array>
#include <optional>

namespace gm {

namespace {

constexpr uint32_t kCheckMask = 255;

constexpr auto kNeighbourOffsets = std::to_array<glm::ivec3>({
    {1, 0, 0},
    {-1, 0, 0},
    {0, 1, 0},
    {0, -1, 0},
    {0, 0, 1},
    {0, 0, -1},
});

}  // namespace

void Channel::Spread(const glm::ivec3& pos, uint8_t level) {
  if (level == 0) return;
  if (!light_->SetLight(pos, id_, level)) return;

  spreadQueue_.push(Node{pos, level});
}

void Channel::Spread(const glm::ivec3& pos) {
  const uint8_t level = GetLight(pos);
  if (level == 0) return;

  spreadQueue_.push(Node{pos, level});
}

void Channel::Remove(const glm::ivec3& pos) {
  const uint8_t level = GetLight(pos);
  if (level == 0) return;

  light_->SetLight(pos, id_, 0);
  removeQueue_.push(Node{pos, level});
}

bool Channel::Update(const util::Deadline& deadline) {
  if (!ProcessRemoveQueue(deadline)) return false;
  return ProcessSpreadQueue(deadline);
}

bool Channel::ProcessRemoveQueue(const util::Deadline& deadline) {
  uint32_t processed = 0;

  while (!removeQueue_.empty()) {
    if ((++processed & kCheckMask) == 0 && deadline.Expired()) return false;

    const Node front = removeQueue_.front();
    removeQueue_.pop();

    for (const glm::ivec3& offset : kNeighbourOffsets) {
      const glm::ivec3 neighborPos = front.pos + offset;

      const std::optional<Voxel> voxel = chunks_->GetVoxel(neighborPos);
      if (!voxel.has_value()) continue;

      const uint8_t neighborLevel = GetLight(neighborPos);
      if (neighborLevel == 0) continue;

      if (neighborLevel < front.level) {
        const BlockLightInfo& info = table_->Get(voxel->id);

        if (info.channel == id_ && info.level != 0) {
          Spread(neighborPos, info.level);
        } else {
          light_->SetLight(neighborPos, id_, 0);
          removeQueue_.push(Node{neighborPos, neighborLevel});
        }
      } else {
        spreadQueue_.push(Node{neighborPos, neighborLevel});
      }
    }
  }

  return true;
}

bool Channel::ProcessSpreadQueue(const util::Deadline& deadline) {
  uint32_t processed = 0;

  while (!spreadQueue_.empty()) {
    if ((++processed & kCheckMask) == 0 && deadline.Expired()) return false;

    const Node front = spreadQueue_.front();
    spreadQueue_.pop();

    if (front.level <= decay_) continue;
    if (GetLight(front.pos) != front.level) continue;

    const uint8_t newLevel = static_cast<uint8_t>(front.level - decay_);

    for (const glm::ivec3& offset : kNeighbourOffsets) {
      const glm::ivec3 neighborPos = front.pos + offset;

      const std::optional<Voxel> voxel = chunks_->GetVoxel(neighborPos);
      if (!voxel.has_value() || !table_->Get(voxel->id).passesLight) continue;

      if (GetLight(neighborPos) < newLevel) {
        Spread(neighborPos, newLevel);
      }
    }
  }

  return true;
}

}  // namespace gm