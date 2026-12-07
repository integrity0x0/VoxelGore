#include "RingWindow.h"

#include <algorithm>
#include <array>
#include <bit>

namespace util {

namespace {
glm::uvec3 Vec3BitCeil(const glm::uvec3& vec) {
  return glm::uvec3(std::bit_ceil(vec.x), std::bit_ceil(vec.y), std::bit_ceil(vec.z));
}

uint32_t SubtractBox(const IBox& a, const IBox& b, std::array<IBox, 6>& out) {
  uint32_t count = 0;
  IBox cur = a;
  for (int32_t i = 0; i < 3; ++i) {
    if (cur.lo [i] < b.lo[i]) {
      IBox slab = cur;
      slab.hi[i] = std::min(cur.hi[i], b.lo[i]);
      out[count++] = slab;
    }
    if (b.hi[i] < cur.hi[i]) {
      IBox slab = cur;
      slab.lo[i] = std::max(cur.lo[i], b.hi[i]);
      out[count++] = slab;
    }
    cur.lo[i] = std::max(cur.lo[i], b.lo[i]);
    cur.hi[i] = std::min(cur.hi[i], b.hi[i]);

    if (cur.lo[i] >= cur.hi[i]) break;
  }
  return count;
}
}  // namespace

RingWindow::RingWindow(const glm::uvec3& size, const glm::ivec3& min)
    : size_(size), capacity_(Vec3BitCeil(size)), mask_(capacity_ - glm::uvec3(1)), min_(min) {}

RingWindow::Delta RingWindow::MoveTo(const glm::ivec3& newMin) {
  const IBox oldBox = MakeBox();
  min_ = newMin;
  const IBox newBox = MakeBox();

  Delta delta;
  delta.removedCount = SubtractBox(oldBox, newBox, delta.removed);
  delta.addedCount = SubtractBox(newBox, oldBox, delta.added);
  return delta;
}

RingWindow::Delta RingWindow::Resize(const glm::uvec3& newSize, const glm::ivec3& newMin) {
  const IBox oldBox = MakeBox();

  size_ = newSize;
  capacity_ = Vec3BitCeil(newSize);
  mask_ = capacity_ - glm::uvec3(1);
  min_ = newMin;

  const IBox newBox = MakeBox();

  Delta delta;
  delta.removedCount = SubtractBox(oldBox, newBox, delta.removed);
  delta.addedCount = SubtractBox(newBox, oldBox, delta.added);
  return delta;
}

}  // namespace util