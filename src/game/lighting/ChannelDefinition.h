#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <limits>
#include <string>
#include <string_view>
#include <utility>

namespace gm {
using ChannelId = uint8_t;

inline constexpr ChannelId kInvalidChannel = std::numeric_limits<ChannelId>::max();
inline constexpr ChannelId kSunId = 0;
inline constexpr std::string_view kSunName = "sun";

struct ChannelDefinition {
  std::string name;
  glm::vec3 color;
  uint8_t decay;

  ChannelDefinition(std::string name, glm::vec3 color, uint8_t decay = 1)
      : name(std::move(name)), color(color), decay(decay) {}
};

}  // namespace gm