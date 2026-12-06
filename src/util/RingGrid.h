#pragma once

#include <cassert>
#include <glm/glm.hpp>
#include <optional>
#include <utility>
#include <vector>

#include "RingWindow.h"

namespace util {

template <typename T>
class RingGrid {
 public:
  struct Delta {
    std::vector<std::pair<glm::ivec3, T>> evicted;
    std::vector<glm::ivec3> added;

    [[nodiscard]] bool IsEmpty() const { return evicted.empty() && added.empty(); }
  };

  explicit RingGrid(const glm::uvec3& size, const glm::ivec3& min = {})
      : window_(size, min), data_(window_.GetSlotCount()) {}

  [[nodiscard]] T* TryGet(const glm::ivec3& coord) {
    if (!Contains(coord)) return nullptr;
    return &data_[window_.SlotIndex(coord)];
  }

  [[nodiscard]] const T* TryGet(const glm::ivec3& coord) const {
    if (!Contains(coord)) return nullptr;
    return &data_[window_.SlotIndex(coord)];
  }

  [[nodiscard]] T& operator[](const glm::ivec3& coord) {
    assert(Contains(coord));
    return data_[window_.SlotIndex(coord)];
  }

  [[nodiscard]] const T& operator[](const glm::ivec3& coord) const {
    assert(Contains(coord));
    return data_[window_.SlotIndex(coord)];
  }

  [[nodiscard]] T& AtSlot(size_t slotIndex) {
    assert(slotIndex < data_.size());
    return data_[slotIndex];
  }

  [[nodiscard]] const T& AtSlot(size_t slotIndex) const {
    assert(slotIndex < data_.size());
    return data_[slotIndex];
  }

  bool Set(const glm::ivec3& coord, T value) {
    if (!Contains(coord)) return false;
    data_[window_.SlotIndex(coord)] = std::move(value);
    return true;
  }

  [[nodiscard]] std::optional<T> Take(const glm::ivec3& coord) {
    if (!Contains(coord)) return std::nullopt;
    return std::move(data_[window_.SlotIndex(coord)]);
  }

  Delta MoveTo(const glm::ivec3& newMin) {
    const auto windowDelta = window_.MoveTo(newMin);
    return ProcessDelta(windowDelta);
  }

  Delta Resize(const glm::uvec3& newSize, const glm::ivec3& newMin) {
    const RingWindow oldWindow = window_;
    std::vector<T> oldData = std::move(data_);

    static_cast<void>(window_.Resize(newSize, newMin));
    data_.clear();
    data_.resize(window_.GetSlotCount());

    Delta result;

    for (glm::ivec3 c : oldWindow.MakeBox()) {
      T& old = oldData[oldWindow.SlotIndex(c)];
      if (window_.Contains(c)) {
        data_[window_.SlotIndex(c)] = std::move(old);
      } else {
        result.evicted.emplace_back(c, std::move(old));
      }
    }

    for (glm::ivec3 c : window_.MakeBox()) {
      if (!oldWindow.Contains(c)) {
        result.added.push_back(c);
      }
    }

    return result;
  }

  [[nodiscard]] bool Contains(const glm::ivec3& coord) const { return window_.Contains(coord); }

  [[nodiscard]] const RingWindow& GetWindow() const { return window_; }
  [[nodiscard]] const glm::ivec3& GetMin() const { return window_.GetMin(); }
  [[nodiscard]] glm::ivec3 GetCenter() const { return window_.GetCenter(); }
  [[nodiscard]] const glm::uvec3& GetSize() const { return window_.GetSize(); }
  [[nodiscard]] size_t GetVolume() const { return window_.GetVolume(); }
  [[nodiscard]] size_t GetSlotCount() const { return window_.GetSlotCount(); }

  template <typename Fn>
  void ForEach(Fn&& fn) {
    for (glm::ivec3 coord : window_.MakeBox()) {
      fn(coord, data_[window_.SlotIndex(coord)]);
    }
  }

  template <typename Fn>
  void ForEach(Fn&& fn) const {
    for (glm::ivec3 coord : window_.MakeBox()) {
      fn(coord, data_[window_.SlotIndex(coord)]);
    }
  }

  template <typename Fn>
  void Initialize(Fn&& fn) {
    for (glm::ivec3 coord : window_.MakeBox()) {
      data_[window_.SlotIndex(coord)] = fn(coord);
    }
  }

 private:
  Delta ProcessDelta(const RingWindow::Delta& windowDelta) {
    Delta result = {};

    for (size_t i = 0; i < windowDelta.removedCount; ++i) {
      const IBox& box = windowDelta.removed[i];
      for (glm::ivec3 coord : box) {
        const size_t idx = window_.SlotIndex(coord);
        result.evicted.emplace_back(coord, std::move(data_[idx]));
      }
    }

    for (size_t i = 0; i < windowDelta.addedCount; ++i) {
      const IBox& box = windowDelta.added[i];
      for (glm::ivec3 coord : box) {
        result.added.push_back(coord);
      }
    }

    return result;
  }

  RingWindow window_;
  std::vector<T> data_;
};

}  // namespace util