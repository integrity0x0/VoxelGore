#pragma once

#include <glm/glm.hpp>
#include <functional>

namespace util {
struct IBox {
  glm::ivec3 lo, hi;

  [[nodiscard]] bool IsEmpty() const { return lo.x >= hi.x || lo.y >= hi.y || lo.z >= hi.z; }
  [[nodiscard]] size_t GetVolume() const {
    if (IsEmpty()) return 0;
    return static_cast<size_t>(hi.x - lo.x) * static_cast<size_t>(hi.y - lo.y) *
           static_cast<size_t>(hi.z - lo.z);
  }

  class Iterator {
   public:
    Iterator(const IBox& box, const glm::ivec3& cur) : box_(box), cur_(cur) {}
    glm::ivec3 operator*() const { return cur_; }
    Iterator& operator++() {
      const IBox& box = box_.get();
      if (++cur_.x >= box.hi.x) {
        cur_.x = box.lo.x;
        if (++cur_.y >= box.hi.y) {
          cur_.y = box.lo.y;
          ++cur_.z;
        }
      }
      return *this;
    }
    bool operator!=(const Iterator& o) const { return cur_ != o.cur_; }

   private:
    std::reference_wrapper<const IBox> box_;
    glm::ivec3 cur_;
  };

  [[nodiscard]] Iterator begin() const { return IsEmpty() ? end() : Iterator(*this, lo); }
  [[nodiscard]] Iterator end() const { return Iterator(*this, {lo.x, lo.y, hi.z}); }
};
}  // namespace util
