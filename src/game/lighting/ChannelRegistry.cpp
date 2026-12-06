#include "ChannelRegistry.h"

#include "ChannelParser.h"

namespace gm {

ChannelRegistry::ChannelRegistry() {
  Add(ChannelDefinition(std::string(kSunName), glm::vec3(1.0f)));
}

ChannelId ChannelRegistry::Find(std::string_view name) const {
  const auto it = ids_.find(name);
  return it != ids_.end() ? it->second : kInvalidChannel;
}

ChannelId ChannelRegistry::Require(std::string_view name) {
  if (const ChannelId id = Find(name); id != kInvalidChannel) {
    return id;
  }

  if (definitions_.size() >= kInvalidChannel) {
    return kInvalidChannel;
  }

  auto definition = ChannelParser::Parse(name);
  if (!definition) {
    return kInvalidChannel;
  }

  return Add(std::move(*definition));
}

ChannelId ChannelRegistry::Add(ChannelDefinition definition) {
  const ChannelId id = static_cast<ChannelId>(definitions_.size());
  ids_.emplace(definition.name, id);
  definitions_.push_back(std::move(definition));
  return id;
}

}  // namespace gm