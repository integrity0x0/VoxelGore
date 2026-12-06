#pragma once

#include <cassert>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "../../util/hashers.h"
#include "ChannelDefinition.h"

namespace gm {

class ChannelRegistry {
 public:
  ChannelRegistry();

  [[nodiscard]] ChannelId Require(std::string_view name);

  [[nodiscard]] ChannelId Find(std::string_view name) const;

  [[nodiscard]] const ChannelDefinition& Get(ChannelId id) const {
    assert(id < definitions_.size());
    return definitions_[id];
  }

  [[nodiscard]] size_t GetSize() const { return definitions_.size(); }

 private:
  ChannelId Add(ChannelDefinition definition);

  std::vector<ChannelDefinition> definitions_;
  std::unordered_map<std::string, ChannelId, util::StringHash, std::equal_to<>> ids_;
};

}  // namespace gm