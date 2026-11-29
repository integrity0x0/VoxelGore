#include "RingIndexer.h"

#include <array>
#include <bit>

namespace util {

namespace {
static glm::vec3 Vec3BitCeil(const glm::uvec3& vec) {
  return glm::uvec3(std::bit_ceil(vec.x), std::bit_ceil(vec.y), std::bit_ceil(vec.z));
}

struct Range {
  int32_t lo, hi;
};

using Box = std::array<Range, 3>;

static void EmitBox(const Box& box, std::vector<glm::ivec3>& out) {
  for (int32_t z = box[2].lo; z < box[2].hi; ++z) {
    for (int32_t y = box[1].lo; y < box[1].hi; ++y) {
      for (int32_t x = box[0].lo; x < box[0].hi; ++x) {
        out.emplace_back(x, y, z);
      }
    }
  }
}

static void CollectDiffs(const glm::ivec3& from, const glm::ivec3& other, const glm::uvec3& size,
                         std::vector<glm::ivec3>& out) {
  Box cur;
  Box cut;
  for (size_t i = 0; i < 3; ++i) {
    int32_t s = static_cast<int32_t>(size[i]);
    cur[i] = {from[i], from[i] + s};
    cut[i] = {other[i], other[i] + s};
  }

  for (size_t i = 0; i < 3; ++i) {
    if (cur[i].lo < cut[i].lo) {
      Box slab = cur;
      slab[i].hi = std::min(cur[i].hi, cut[i].lo);
      EmitBox(slab, out);
    }
    if (cut[i].hi < cur[i].hi) {
      Box slab = cur;
      slab[i].lo = std::max(cur[i].lo, cut[i].hi);
      EmitBox(slab, out);
    }

    cur[i].lo = std::max(cur[i].lo, cut[i].lo);
    cur[i].hi = std::min(cur[i].hi, cut[i].hi);
    if (cur[i].lo >= cur[i].hi) return;
  }
}
}  // namespace

RingIndexer::RingIndexer(const glm::uvec3& size, const glm::ivec3& origin)
    : size_(size), capacity_(Vec3BitCeil(size)), mask_(capacity_ - glm::uvec3(1)), origin_(origin) {
}

void RingIndexer::Recenter(const glm::ivec3& origin, std::vector<glm::ivec3>& removed,
                           std::vector<glm::ivec3>& added) {
  CollectDiffs(origin_, origin, size_, removed); // dt = old - new
  CollectDiffs(origin, origin_, size_, added); // dt = new - old
  origin_ = origin;
}

}  // namespace util