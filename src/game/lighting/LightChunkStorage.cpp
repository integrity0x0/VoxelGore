#include "LightChunkStorage.h"

#include <utility>

namespace gm {

uint8_t LightChunkStorage::GetLight(const glm::ivec3& voxelPos, uint8_t channel) const {
  const LightChunkSet* chunk = grid_.TryGet(VoxelToChunk(voxelPos));
  if (chunk == nullptr) return 0;

  return chunk->GetLight(VoxelToLocal(voxelPos), channel);
}   

bool LightChunkStorage::SetLight(const glm::ivec3& voxelPos, uint8_t channel, uint8_t level) {
  LightChunkSet* chunk = grid_.TryGet(VoxelToChunk(voxelPos));
  if (chunk == nullptr) return false;

<<<<<<< HEAD
  if (!chunk->SetLight(VoxelToLocal(voxelPos), channel, level)) {
    return false;
  }
=======
  chunk->SetLight(VoxelToLocal(voxelPos), channel, level);

>>>>>>> 677bb53 (endless world)
  modifications_.get().MarkAround(voxelPos);
  return true;
}

bool LightChunkStorage::ContainsVoxel(const glm::ivec3& voxelPos) const {
  return grid_.Contains(VoxelToChunk(voxelPos));
}

LightChunkSet* LightChunkStorage::TryGetChunk(const glm::ivec3& chunkPos) {
  return grid_.TryGet(chunkPos);
}

const LightChunkSet* LightChunkStorage::TryGetChunk(const glm::ivec3& chunkPos) const {
  return grid_.TryGet(chunkPos);
}

LightChunkSet& LightChunkStorage::GetChunk(const glm::ivec3& chunkPos) { return grid_[chunkPos]; }

const LightChunkSet& LightChunkStorage::GetChunk(const glm::ivec3& chunkPos) const {
  return grid_[chunkPos];
}

bool LightChunkStorage::SetChunk(const glm::ivec3& chunkPos, LightChunkSet chunk) {
  return grid_.Set(chunkPos, std::move(chunk));
}

std::optional<LightChunkSet> LightChunkStorage::TakeChunk(const glm::ivec3& chunkPos) {
  return grid_.Take(chunkPos);
}

bool LightChunkStorage::ContainsChunk(const glm::ivec3& chunkPos) const {
  return grid_.Contains(chunkPos);
}

LightChunkStorage::Delta LightChunkStorage::MoveTo(const glm::ivec3& newMinChunk) {
  return grid_.MoveTo(newMinChunk);
}

LightChunkStorage::Delta LightChunkStorage::Resize(const glm::uvec3& newSize,
                                                   const glm::ivec3& newMinChunk) {
  return grid_.Resize(newSize, newMinChunk);
}

}  // namespace gm