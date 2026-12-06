#include "Lighting.h"

#include <algorithm>
#include <array>
#include <optional>

#include "../voxel/Chunk.h"

namespace gm {

namespace {

constexpr uint8_t kSunLight = 15;

constexpr size_t kFirstColorChannel = kSunId + 1;

constexpr auto kNeighbourOffsets = std::to_array<glm::ivec3>({
    {1, 0, 0},
    {-1, 0, 0},
    {0, 1, 0},
    {0, -1, 0},
    {0, 0, 1},
    {0, 0, -1},
});

static int32_t WindowMinY(const ChunkStorage& chunks) {
  return chunks.GetMin().y * static_cast<int32_t>(Chunk::kLength);
}

}

void Lighting::LightUp() {
  constexpr int kLength = static_cast<int>(Chunk::kLength);

  const glm::ivec3 minPos = glm::ivec3(chunks_.get().GetMin()) * kLength;
  const glm::ivec3 maxPos = minPos + glm::ivec3(chunks_.get().GetSize()) * kLength;

  for (int x = minPos.x; x < maxPos.x; ++x) {
    for (int z = minPos.z; z < maxPos.z; ++z) {
      bool sunBlocked = false;

      for (int y = maxPos.y - 1; y >= minPos.y; --y) {
        const glm::ivec3 pos{x, y, z};

        const std::optional<Voxel> voxel = chunks_.get().GetVoxel(pos);
        if (!voxel.has_value()) break;

        const BlockLightInfo& info = table_.Get(voxel->id);

        if (info.Emits()) {
          channels_[info.channel].Spread(pos, info.level);
        }

        if (!sunBlocked && info.passesLight) {
          sun().Spread(pos, kSunLight);
        }

        if (!info.passesLight) {
          sunBlocked = true;
        }
      }
    }
  }

  for (Channel& channel : channels_) {
    channel.Update();
  }
}

void Lighting::OnVoxelSet(const glm::ivec3& pos, const Voxel& voxel) {
  const BlockLightInfo& info = table_.Get(voxel.id);
  bool isPassingLight = info.passesLight;
  int32_t minY = WindowMinY(chunks_);

  for (size_t i = kFirstColorChannel; i < channels_.size(); ++i) {
    channels_[i].Remove(pos);
  }

  for (size_t i = kFirstColorChannel; i < channels_.size(); ++i) {
    channels_[i].Update();
  }

  if (!isPassingLight) {
    sun().Remove(pos);

    for (int y = pos.y - 1; y >= minY; --y) {
      const glm::ivec3 currentPos{pos.x, y, pos.z};

      const std::optional<Voxel> currentVoxel = chunks_.get().GetVoxel(currentPos);
      if (!currentVoxel.has_value()) break;
      if (!table_.Get(currentVoxel->id).passesLight) break;

      sun().Remove(currentPos);
    }
  } else {
    const glm::ivec3 abovePos = pos + glm::ivec3(0, 1, 0);

    if (sun().GetLight(abovePos) == kSunLight) {
      for (int y = pos.y; y >= minY; --y) {
        const glm::ivec3 currentPos{pos.x, y, pos.z};

        const std::optional<Voxel> currentVoxel = chunks_.get().GetVoxel(currentPos);
        if (!currentVoxel.has_value()) break;
        if (!table_.Get(currentVoxel->id).passesLight) break;

        sun().Spread(currentPos, kSunLight);
      }
    }
  }

  sun().Update();

  for (const glm::ivec3& offset : kNeighbourOffsets) {
    const glm::ivec3 neighborPos = pos + offset;

    for (size_t i = kFirstColorChannel; i < channels_.size(); ++i) {
      channels_[i].Spread(neighborPos);
    }
    sun().Spread(neighborPos);
  }

  if (info.Emits()) {
    channels_[info.channel].Spread(pos, info.level);
  }

  for (size_t i = kFirstColorChannel; i < channels_.size(); ++i) {
    channels_[i].Update();
  }
  sun().Update();
}

glm::vec4 Lighting::GetColor(const glm::ivec3& pos) const {
  const LightChunkSet* set = light_.TryGetChunk(LightChunkStorage::VoxelToChunk(pos));
  if (set == nullptr) {
    return glm::vec4(0.0f);
  }

  const glm::ivec3 localPos = glm::ivec3(LightChunkStorage::VoxelToLocal(pos));
  const auto& lights = set->chunks;

  const float sun = (kSunId < lights.size() && lights[kSunId])
                        ? static_cast<float>(lights[kSunId]->Get(localPos)) / 15.0f
                        : 0.0f;

  glm::vec3 color(0.0f);

  const size_t count = std::min(lights.size(), registry_.GetSize());
  for (size_t id = kFirstColorChannel; id < count; ++id) {
    if (!lights[id]) continue;

    const float strength = static_cast<float>(lights[id]->Get(localPos)) / 15.0f;
    const glm::vec3 channelColor = registry_.Get(static_cast<ChannelId>(id)).color * strength;

    color = glm::max(color, channelColor);
  }

  return glm::vec4(color, sun);
}

}  // namespace gm