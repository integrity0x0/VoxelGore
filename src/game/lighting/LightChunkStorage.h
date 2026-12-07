#pragma once

#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <optional>

#include "../../util/RingGrid.h"
#include "LightChunkSet.h"
#include "../voxel/ChunkModifications.h"

namespace gm {

class LightChunkStorage {
 public:
  using Grid = util::RingGrid<LightChunkSet>;
  using Delta = Grid::Delta;

  explicit LightChunkStorage(const glm::uvec3& size, const glm::ivec3& minChunk, ChunkModifications& modifications)
      : modifications_(modifications), grid_(size, minChunk) {}

  [[nodiscard]] uint8_t GetLight(const glm::ivec3& voxelPos, uint8_t channel) const;

  bool SetLight(const glm::ivec3& voxelPos, uint8_t channel, uint8_t level);

  [[nodiscard]] bool ContainsVoxel(const glm::ivec3& voxelPos) const;

  [[nodiscard]] LightChunkSet* TryGetChunk(const glm::ivec3& chunkPos);
  [[nodiscard]] const LightChunkSet* TryGetChunk(const glm::ivec3& chunkPos) const;

  [[nodiscard]] LightChunkSet& GetChunk(const glm::ivec3& chunkPos);
  [[nodiscard]] const LightChunkSet& GetChunk(const glm::ivec3& chunkPos) const;

  bool SetChunk(const glm::ivec3& chunkPos, LightChunkSet chunk);
  [[nodiscard]] std::optional<LightChunkSet> TakeChunk(const glm::ivec3& chunkPos);

  [[nodiscard]] bool ContainsChunk(const glm::ivec3& chunkPos) const;

  Delta MoveTo(const glm::ivec3& newMinChunk);
  Delta Resize(const glm::uvec3& newSize, const glm::ivec3& newMinChunk);

  [[nodiscard]] const util::RingWindow& GetWindow() const { return grid_.GetWindow(); }
  [[nodiscard]] const glm::ivec3& GetMin() const { return grid_.GetMin(); }
  [[nodiscard]] glm::ivec3 GetCenter() const { return grid_.GetCenter(); }
  [[nodiscard]] const glm::uvec3& GetSize() const { return grid_.GetSize(); }
  [[nodiscard]] size_t GetVolume() const { return grid_.GetVolume(); }
  [[nodiscard]] size_t GetSlotCount() const { return grid_.GetSlotCount(); }

  template <typename Fn>
  void ForEach(Fn&& fn) {
    grid_.ForEach(std::forward<Fn>(fn));
  }

  template <typename Fn>
  void ForEach(Fn&& fn) const {
    grid_.ForEach(std::forward<Fn>(fn));
  }

  [[nodiscard]] static glm::ivec3 VoxelToChunk(const glm::ivec3& voxelPos) {
    return voxelPos >> static_cast<int32_t>(LightChunk::kLengthBits);
  }

  [[nodiscard]] static glm::uvec3 VoxelToLocal(const glm::ivec3& voxelPos) {
    return glm::uvec3(voxelPos & static_cast<int32_t>(LightChunk::kMask));
  }

 private:
  std::reference_wrapper<ChunkModifications> modifications_;
  Grid grid_;
};

}  // namespace gm