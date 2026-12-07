#pragma once

#include <cstdint>
#include <functional>
#include <glm/glm.hpp>
#include <vector>

#include "../util/Deadline.h"
#include "../util/RingGrid.h"
#include "lighting/Lighting.h"
#include "voxel/BlockManager.h"
#include "voxel/ChunkGenerator.h"
#include "voxel/ChunkModifications.h"
#include "voxel/ChunkStorage.h"

namespace gm {

// Стримит мир колонками (x, z) на всю высоту окна. У колонки три шага, каждый ждёт соседей:
//   Empty     -> Generated : генерация вокселей;
//   Generated -> Lit       : засев света; нужны сгенерированные 3x3 колонок (свет идёт до 15
//   блоков,
//                            чанк 32, значит дальше соседа он не уходит);
//   Lit       -> Meshed    : свет итоговый; нужны освещённые 3x3 колонок и пустые очереди BFS.
// Поэтому внешнее кольцо окна только генерируется, второе кольцо ещё и освещается, и лишь внутри
// них меши строятся. Размер окна ChunkStorage = радиус видимости + 2 колонки.
class WorldStreamer {
 public:
  WorldStreamer(ChunkStorage& chunkStorage, Lighting& lighting, ChunkModifications& modifications,
                BlockManager& blockManager);

<<<<<<< HEAD
  // Центрирует окно на колонке чанка centerChunk (y игнорируется, окно по высоте неподвижно).
  // Можно звать каждый кадр: если окно не сдвинулось, ничего не делает.
  void MoveCenterTo(const glm::ivec3& centerChunk);

  // Выполняет работу, пока не истечёт deadline, от ближних колонок к дальним.
  // Минимум одна единица работы за вызов. Возвращает true, когда делать больше нечего.
  bool Update(const util::Deadline& deadline);

  // Можно ли строить меш чанка: колонка прошла все шаги, свет вокруг итоговый.
  [[nodiscard]] bool IsMeshable(const glm::ivec3& chunkPos) const;
=======
  void MoveCenterTo(const glm::ivec3& centerChunk);

  bool Update(const util::Deadline& deadline);

  [[nodiscard]] bool IsMeshable(const glm::ivec3& chunkPos) const;

  static constexpr int32_t kMargin = 2;
>>>>>>> 677bb53 (endless world)

 private:
  enum class Stage : uint8_t { Empty, Generated, Lit, Meshed };
  using Columns = util::RingGrid<Stage>;

  [[nodiscard]] static glm::ivec3 ColumnKey(const glm::ivec2& column) {
    return {column.x, 0, column.y};
  }

<<<<<<< HEAD
  bool GenerateColumn(const glm::ivec2& column, const util::Deadline& deadline);
  [[nodiscard]] bool NeighboursAtLeast(const glm::ivec2& column, Stage required) const;
  void MarkColumnDirty(const glm::ivec2& column);
=======
  bool GenerateColumn(glm::ivec2 column, const util::Deadline& deadline);
  [[nodiscard]] bool NeighboursAtLeast(glm::ivec2 column, Stage required) const;
  void MarkColumnDirty(glm::ivec2 column);
>>>>>>> 677bb53 (endless world)

  std::reference_wrapper<ChunkStorage> chunkStorage_;
  std::reference_wrapper<Lighting> lighting_;
  std::reference_wrapper<ChunkModifications> modifications_;
  ChunkGenerator generator_;

  Columns columns_;
  std::vector<glm::ivec2> order_;
};

}  // namespace gm
