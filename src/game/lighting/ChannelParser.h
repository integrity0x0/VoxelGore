#pragma once

#include <string>
#include <string_view>
#include <optional>

#include "ChannelDefinition.h"
#include "../../core/PathPrefixes.h"

namespace gm {
class ChannelParser {
 public:
  static const std::string kChannelsDir;

  ChannelParser() = delete;

  [[nodiscard]] static std::optional<ChannelDefinition> Parse(std::string_view name);
};
}  // namespace gm
