#include "ChannelParser.h"

#include <nlohmann/json.hpp>

#include "../../util/files.h"

namespace gm {
const std::string ChannelParser::kChannelsDir = core::kAssetsPrefix + "channels/";

std::optional<ChannelDefinition> ChannelParser::Parse(std::string_view name) {
  const std::string text = util::ReadFile(kChannelsDir + std::string(name) + ".json");

  const nlohmann::json j = nlohmann::json::parse(text, nullptr, false);
  if (j.is_discarded() || !j.is_object()) {
    return std::nullopt;
  }

  auto colorIt = j.find("color");
  if (colorIt == j.end() || !colorIt->is_array() || colorIt->size() != 3) {
    return std::nullopt;
  }

  glm::vec3 color;
  for (int i = 0; i < 3; ++i) {
    if (!(*colorIt)[i].is_number()) {
      return std::nullopt;
    }
    color[i] = std::clamp((*colorIt)[i].get<float>(), 0.0f, 1.0f);
  }

  return ChannelDefinition(std::string(name), color);
}
}  // namespace gm