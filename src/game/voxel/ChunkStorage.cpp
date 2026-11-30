// =============================================
// ChunkStorage.cpp
// =============================================
#include "ChunkStorage.h"

namespace gm {

ChunkStorage::ChunkStorage(const glm::uvec3& size, const glm::ivec3& origin)
    : window_(size, origin) {
  slots_.resize(window_.GetSlotCount());
}

bool ChunkStorage::Contains(const glm::ivec3& coord) const {
  const auto box = window_.MakeBox();
  return coord.x >= box.lo.x && coord.x < box.hi.x && coord.y >= box.lo.y && coord.y < box.hi.y &&
         coord.z >= box.lo.z && coord.z < box.hi.z;
}

Chunk* ChunkStorage::Get(const glm::ivec3& coord) {
  const size_t idx = window_.SlotIndex(coord);
  assert(idx < slots_.size());
  return slots_[idx].get();
}

const Chunk* ChunkStorage::Get(const glm::ivec3& coord) const {
  return const_cast<ChunkStorage*>(this)->Get(coord);
}

void ChunkStorage::Set(const glm::ivec3& coord, std::unique_ptr<Chunk> chunk) {
  assert(chunk);
  assert(Contains(coord));

  size_t idx = window_.SlotIndex(coord);
  assert(idx < slots_.size());
  assert(!slots_[idx]);
  slots_[idx] = std::move(chunk);
}

ChunkStorage::WindowUpdate ChunkStorage::ApplyGeometricDelta(const util::RingWindow::Delta& delta) {
  WindowUpdate upd;

  for (size_t i = 0; i < delta.removedCount; ++i) {
    for (glm::ivec3 c : delta.removed[i]) {
      const size_t idx = window_.SlotIndex(c);
      assert(idx < slots_.size());
      if (slots_[idx]) {
        assert(slots_[idx]->GetPos() == c);
        upd.evicted.emplace_back(c, std::move(slots_[idx]));
      }
    }
  }

  for (size_t i = 0; i < delta.addedCount; ++i) {
    for (glm::ivec3 c : delta.added[i]) {
      upd.needed.push_back(c);
    }
  }

  return upd;
}

ChunkStorage::WindowUpdate ChunkStorage::MoveTo(const glm::ivec3& newOrigin) {
  const auto delta = window_.MoveTo(newOrigin);
  return ApplyGeometricDelta(delta);
}

ChunkStorage::WindowUpdate ChunkStorage::MoveCenterTo(const glm::ivec3& center) {
  const glm::ivec3 origin = center - glm::ivec3(window_.GetSize()) / 2;
  return MoveTo(origin);
}

ChunkStorage::WindowUpdate ChunkStorage::Resize(const glm::uvec3& newSize) { return {}; }

}  // namespace gm