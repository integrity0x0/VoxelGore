#pragma once

#include <glm/glm.hpp>
#include <memory>
#include <optional>

#include "../../util/RingGrid.h"
#include "Chunk.h"
#include "Coords.h"

namespace gm {

class ChunkStorage {
 public:
  using Grid = util::RingGrid<std::unique_ptr<Chunk>>;
  using Delta = Grid::Delta;

  explicit ChunkStorage(const glm::uvec3& size, const glm::ivec3& min = {}) : grid_(size, min) {}

  [[nodiscard]] bool InWindow(const glm::ivec3& chunkPos) const { return grid_.Contains(chunkPos); }

  [[nodiscard]] Chunk* GetChunk(const glm::ivec3& chunkPos) {
    auto* slot = grid_.TryGet(chunkPos);
    return slot ? slot->get() : nullptr;
  }

  [[nodiscard]] const Chunk* GetChunk(const glm::ivec3& chunkPos) const {
    const auto* slot = grid_.TryGet(chunkPos);
    return slot ? slot->get() : nullptr;
  }

  [[nodiscard]] bool IsLoaded(const glm::ivec3& chunkPos) const {
    return GetChunk(chunkPos) != nullptr;
  }

  bool Put(const glm::ivec3& chunkPos, std::unique_ptr<Chunk> chunk) {
    return grid_.Set(chunkPos, std::move(chunk));
  }

  [[nodiscard]] std::unique_ptr<Chunk> Take(const glm::ivec3& chunkPos) {
    auto taken = grid_.Take(chunkPos);
    return taken ? std::move(*taken) : nullptr;
  }

  [[nodiscard]] std::optional<Voxel> GetVoxel(const glm::ivec3& worldPos) const {
    const Chunk* chunk = GetChunk(coords::ToChunk(worldPos));
    if (chunk == nullptr) return std::nullopt;
    return chunk->GetVoxel(coords::ToLocal(worldPos));
  }

  [[nodiscard]] Voxel GetVoxelOr(const glm::ivec3& worldPos, Voxel fallback) const {
    return GetVoxel(worldPos).value_or(fallback);
  }

  bool SetVoxel(const glm::ivec3& worldPos, const Voxel& voxel) {
    Chunk* chunk = GetChunk(coords::ToChunk(worldPos));
    if (chunk == nullptr) return false;
    chunk->SetVoxel(coords::ToLocal(worldPos), voxel);
    return true;
  }

  Delta MoveTo(const glm::ivec3& newMin) { return grid_.MoveTo(newMin); }

  Delta MoveCenterTo(const glm::ivec3& center) {
    return grid_.MoveTo(util::RingWindow::MinFromCenter(center, grid_.GetSize()));
  }

  [[nodiscard]] const glm::ivec3& GetMin() const { return grid_.GetMin(); }
  [[nodiscard]] glm::ivec3 GetCenter() const { return grid_.GetCenter(); }
  [[nodiscard]] const glm::uvec3& GetSize() const { return grid_.GetSize(); }
  [[nodiscard]] size_t GetSlotCount() const { return grid_.GetSlotCount(); }
  [[nodiscard]] const util::RingWindow& GetWindow() const { return grid_.GetWindow(); }

  template <typename Fn>
  void ForEachLoaded(Fn&& fn) {
    grid_.ForEach([&](const glm::ivec3& pos, std::unique_ptr<Chunk>& chunk) {
      if (chunk) fn(pos, *chunk);
    });
  }

  template <typename Fn>
  void ForEachLoaded(Fn&& fn) const {
    grid_.ForEach([&](const glm::ivec3& pos, const std::unique_ptr<Chunk>& chunk) {
      if (chunk) fn(pos, *chunk);
    });
  }

 private:
  Grid grid_;
};

}  // namespace gm