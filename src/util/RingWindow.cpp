#include "RingWindow.h"

#include <array>
#include <bit>

namespace util {

namespace {
static glm::uvec3 Vec3BitCeil(const glm::uvec3& vec) {
  return glm::uvec3(std::bit_ceil(vec.x), std::bit_ceil(vec.y), std::bit_ceil(vec.z));
}

static uint32_t SubtractBox(const IBox& a, const IBox& b, std::array<IBox, 6>& out) {
  uint32_t count = 0;
  IBox cur = a;
  for (size_t i = 0; i < 3; ++i) {
    if (cur.lo[i] < b.lo[i]) {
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

RingWindow::RingWindow(const glm::uvec3& size, const glm::ivec3& origin)
    : size_(size), capacity_(Vec3BitCeil(size)), mask_(capacity_ - glm::uvec3(1)), origin_(origin) {
}

RingWindow::Delta RingWindow::MoveTo(const glm::ivec3& newOrigin) {
  glm::ivec3 halfSize = glm::ivec3(static_cast<int32_t>(size_.x), static_cast<int32_t>(size_.y),
                                   static_cast<int32_t>(size_.z)) / 2;
  IBox oldBox{origin_ - halfSize, origin_ + halfSize};
  IBox newBox{newOrigin - halfSize, newOrigin + halfSize};

  Delta delta;
  delta.removedCount = SubtractBox(oldBox, newBox, delta.removed);
  delta.addedCount = SubtractBox(newBox, oldBox, delta.added);

  origin_ = newOrigin;

  return delta;
}

RingWindow::Delta RingWindow::Resize(const glm::uvec3& newSize) {
  glm::ivec3 halfSize = glm::ivec3(newSize) / 2;
  glm::ivec3 newHalfSize = glm::ivec3(newSize) / 2;

  IBox oldBox{origin_ - halfSize, origin_ + halfSize};
  IBox newBox{origin_ - newHalfSize, origin_ + newHalfSize};

  Delta delta;
  delta.removedCount = SubtractBox(oldBox, newBox, delta.removed);
  delta.addedCount = SubtractBox(newBox, oldBox, delta.added);

  size_ = newSize;

  return delta;
}

}  // namespace util