#include "Lighting.h"

#include <algorithm>
#include <array>
#include <optional>

#include "../voxel/Chunk.h"

namespace gm {

namespace {

constexpr uint8_t kSunLight = 15;
constexpr int kChunkLength = static_cast<int>(Chunk::kLength);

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

}  // namespace

void Lighting::LightUp() {
  const ChunkStorage& chunks = chunks_;
  const glm::ivec2 minXZ = glm::ivec2(chunks.GetMin().x, chunks.GetMin().z) * kChunkLength;
  const glm::ivec2 sizeXZ = glm::ivec2(chunks.GetSize().x, chunks.GetSize().z) * kChunkLength;

  SeedColumns(minXZ, minXZ + sizeXZ);
  static_cast<void>(Update(util::Deadline::Infinite()));
}

void Lighting::LightUpColumn(const glm::ivec2& column) {
  SeedColumns(column * kChunkLength, (column + glm::ivec2(1)) * kChunkLength);
}

bool Lighting::Update(const util::Deadline& deadline) {
  for (Channel& channel : channels_) {
    if (!channel.Update(deadline)) return false;
  }
  return true;
}

bool Lighting::IsIdle() const {
  for (const Channel& channel : channels_) {
    if (!channel.IsIdle()) return false;
  }
  return true;
}

void Lighting::SeedColumns(glm::ivec2 minXZ, glm::ivec2 maxXZ) {
  const ChunkStorage& chunks = chunks_;
  int32_t minY = WindowMinY(chunks);
  int32_t maxY = minY + static_cast<int>(chunks.GetSize().y) * kChunkLength;

  for (int32_t x = minXZ.x; x < maxXZ.x; ++x) {
    for (int32_t z = minXZ.y; z < maxXZ.y; ++z) {
      bool sunBlocked = false;

      for (int32_t y = maxY - 1; y >= minY; --y) {
        glm::ivec3 pos(x, y, z);

        std::optional<Voxel> voxel = chunks.GetVoxel(pos);
        if (!voxel.has_value()) break;

        const BlockLightInfo& info = table_.Get(voxel->id);

        if (info.Emits() && channels_[info.channel].GetLight(pos) < info.level) {
          channels_[info.channel].Spread(pos, info.level);
        }

        if (!sunBlocked && info.passesLight && sun().GetLight(pos) < kSunLight) {
          sun().Spread(pos, kSunLight);
        }

        if (!info.passesLight) {
          sunBlocked = true;
        }
      }
    }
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
      glm::ivec3 currentPos{pos.x, y, pos.z};

      std::optional<Voxel> currentVoxel = chunks_.get().GetVoxel(currentPos);
      if (!currentVoxel.has_value()) break;
      if (!table_.Get(currentVoxel->id).passesLight) break;

      sun().Remove(currentPos);
    }
  } else {
    glm::ivec3 abovePos = pos + glm::ivec3(0, 1, 0);

    if (sun().GetLight(abovePos) == kSunLight) {
      for (int y = pos.y; y >= minY; --y) {
        glm::ivec3 currentPos{pos.x, y, pos.z};

        std::optional<Voxel> currentVoxel = chunks_.get().GetVoxel(currentPos);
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

  glm::ivec3 localPos = glm::ivec3(LightChunkStorage::VoxelToLocal(pos));
  const auto& lights = set->chunks;

  float sun = (kSunId < lights.size() && lights[kSunId])
                  ? static_cast<float>(lights[kSunId]->Get(localPos)) / 15.0f
                  : 0.0f;

  glm::vec3 color(0.0f);

  size_t count = std::min(lights.size(), registry_.GetSize());
  for (size_t id = kFirstColorChannel; id < count; ++id) {
    if (!lights[id]) continue;

    float strength = static_cast<float>(lights[id]->Get(localPos)) / 15.0f;
    glm::vec3 channelColor = registry_.Get(static_cast<ChannelId>(id)).color * strength;

    color = glm::max(color, channelColor);
  }

  return glm::vec4(color, sun);
}

}  // namespace gm