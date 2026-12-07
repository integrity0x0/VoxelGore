#include "WorldStreamer.h"

#include <algorithm>
#include <memory>

namespace gm {

namespace {

static bool CloserToOrigin(glm::ivec2 a, glm::ivec2 b) {
  return a.x * a.x + a.y * a.y < b.x * b.x + b.y * b.y;
}

}  // namespace

WorldStreamer::WorldStreamer(ChunkStorage& chunkStorage, Lighting& lighting,
                             ChunkModifications& modifications, BlockManager& blockManager)
    : chunkStorage_(chunkStorage),
      lighting_(lighting),
      modifications_(modifications),
      generator_(blockManager),
      columns_(glm::uvec3(chunkStorage.GetSize().x, 1u, chunkStorage.GetSize().z),
               glm::ivec3(chunkStorage.GetMin().x, 0, chunkStorage.GetMin().z)) {
  glm::ivec2 size(chunkStorage.GetSize().x, chunkStorage.GetSize().z);
  glm::ivec2 lo = -(size / 2);
  const glm::ivec2 hi = size - size / 2;

  order_.reserve(static_cast<size_t>(size.x) * static_cast<size_t>(size.y));
  for (int32_t z = lo.y; z < hi.y; ++z) {
    for (int32_t x = lo.x; x < hi.x; ++x) {
      order_.emplace_back(x, z);
    }
  }
  std::stable_sort(order_.begin(), order_.end(), CloserToOrigin);
}

void WorldStreamer::MoveCenterTo(const glm::ivec3& centerChunk) {
  ChunkStorage& chunks = chunkStorage_;
  glm::ivec3 oldMin = chunks.GetMin();

  glm::ivec3 newMin = util::RingWindow::MinFromCenter(glm::ivec3(centerChunk.x, 0, centerChunk.z),
                                                      chunks.GetSize());
  newMin.y = oldMin.y;
  if (newMin == oldMin) return;

  std::ignore = chunks.MoveTo(newMin);

  Columns::Delta delta = columns_.MoveTo(glm::ivec3(newMin.x, 0, newMin.z));
  for (const glm::ivec3& column : delta.added) {
    columns_.Set(column, Stage::Empty);
  }

  lighting_.get().SyncWindow();
}

bool WorldStreamer::Update(const util::Deadline& deadline) {
  Lighting& lighting = lighting_;
  glm::ivec3 center = chunkStorage_.get().GetCenter();
  glm::ivec2 centerColumn(center.x, center.z);

<<<<<<< HEAD
  std::ignore = lighting.Update(deadline);

  bool didWork = false;
  bool interrupted = false;

  for (const glm::ivec2& offset : order_) {
    if (didWork && deadline.Expired()) {
      interrupted = true;
=======
  lighting.Update(deadline);

  bool didWork = false;

  for (const glm::ivec2& offset : order_) {
    if (didWork && deadline.Expired()) {
>>>>>>> 677bb53 (endless world)
      break;
    }

    glm::ivec2 column = centerColumn + offset;
    Stage* stage = columns_.TryGet(ColumnKey(column));
    if (stage == nullptr) continue;

    switch (*stage) {
      case Stage::Empty:
        if (GenerateColumn(column, deadline)) *stage = Stage::Generated;
        didWork = true;
        break;

      case Stage::Generated:
        if (!NeighboursAtLeast(column, Stage::Generated)) break;
        lighting.LightUpColumn(column);
        *stage = Stage::Lit;
        didWork = true;
        break;

      case Stage::Lit:
        if (!NeighboursAtLeast(column, Stage::Lit) || !lighting.IsIdle()) break;
        *stage = Stage::Meshed;
        MarkColumnDirty(column);
        didWork = true;
        break;

      case Stage::Meshed:
        break;
    }
  }

<<<<<<< HEAD
  return !didWork && !interrupted && lighting.IsIdle();
=======
  return !didWork && lighting.IsIdle();
>>>>>>> 677bb53 (endless world)
}

bool WorldStreamer::IsMeshable(const glm::ivec3& chunkPos) const {
  if (!chunkStorage_.get().InWindow(chunkPos)) return false;

  const Stage* stage = columns_.TryGet(glm::ivec3(chunkPos.x, 0, chunkPos.z));
  return stage != nullptr && *stage == Stage::Meshed;
}

bool WorldStreamer::GenerateColumn(glm::ivec2 column, const util::Deadline& deadline) {
  ChunkStorage& chunks = chunkStorage_;
  int32_t minY = chunks.GetMin().y;
  int32_t maxY = minY + static_cast<int32_t>(chunks.GetSize().y);

  for (int32_t y = minY; y < maxY; ++y) {
    const glm::ivec3 chunkPos(column.x, y, column.y);
    if (chunks.IsLoaded(chunkPos)) continue;

    std::unique_ptr<Chunk> chunk = std::make_unique<Chunk>();
<<<<<<< HEAD
    generator_.GenerateChunk(*chunk);
=======
    generator_.GenerateChunk(glm::ivec3(column.x, y, column.y), *chunk);
>>>>>>> 677bb53 (endless world)
    chunks.Put(chunkPos, std::move(chunk));
    if (y + 1 < maxY && deadline.Expired()) return false;
  }

  return true;
}

bool WorldStreamer::NeighboursAtLeast(glm::ivec2 column, Stage required) const {
  for (int32_t dz = -1; dz <= 1; ++dz) {
    for (int32_t dx = -1; dx <= 1; ++dx) {
      const Stage* stage = columns_.TryGet(ColumnKey(column + glm::ivec2(dx, dz)));
      if (stage == nullptr || *stage < required) return false;
    }
  }
  return true;
}

void WorldStreamer::MarkColumnDirty(glm::ivec2 column) {
  const ChunkStorage& chunks = chunkStorage_;
  int32_t minY = chunks.GetMin().y;
  int32_t maxY = minY + static_cast<int32_t>(chunks.GetSize().y);

  for (int32_t y = minY; y < maxY; ++y) {
    modifications_.get().MarkChunk(glm::ivec3(column.x, y, column.y));
  }
}

}  // namespace gm