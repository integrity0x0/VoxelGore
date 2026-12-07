#pragma once

#include <chrono>

namespace util {
class Deadline {
 public:
  using Clock = std::chrono::steady_clock;

  explicit Deadline(std::chrono::microseconds budget) : end_(Clock::now() + budget) {}

  [[nodiscard]] static Deadline Infinite() { return Deadline(Clock::time_point::max()); }

  [[nodiscard]] bool Expired() const { return Clock::now() >= end_; }

 private:
  explicit Deadline(Clock::time_point end) : end_(end) {}

  Clock::time_point end_;
};

}  // namespace util
