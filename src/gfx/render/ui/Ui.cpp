#include "Ui.h"

#include <string_view>

#include "../../../core/PathPrefixes.h"

namespace gfx {
namespace {
static const std::string kBlankPath = core::kAssetsPrefix + "images/blank.png";
static constexpr std::string_view kBlankName = "blank";

std::string MakePagePath(std::string_view assetRoot, std::string_view id) {
  return std::string(assetRoot) + "pages/" + std::string(id) + ".xml";
}
}  // namespace

UiRenderer Ui::CreateRenderer(const vkcore::Device& device,
                              vkcore::BufferAllocator& bufferAllocator,
                              const vkcore::RenderPass& renderPass,
                              const ShaderCompiler& shaderCompiler,
                              MaterialManager& materialManager, uint32_t framesCount) {
  auto* material = materialManager.TryGet(materialManager.Load(kBlankPath, kBlankName));
  if (!material) throw std::runtime_error("Unable to load blank image:" + kBlankPath);
  UiTextureRegion reg(material->id);
  return UiRenderer(device, bufferAllocator, materialManager, renderPass, shaderCompiler, reg,
                    framesCount);
}

Ui::Ui(const vkcore::Device& device, vkcore::BufferAllocator& bufferAllocator,
       const vkcore::RenderPass& renderPass, const ShaderCompiler& shaderCompiler,
       script::LuaState& luaState, MaterialManager& materialManager, FontManager& fontManager,
       uint32_t framesCount)
    : parserCtxt_(luaState, materialManager, fontManager, core::kAssetsPrefix),
      renderer_(CreateRenderer(device, bufferAllocator, renderPass, shaderCompiler, materialManager,
                               framesCount)),
      triggerDispatcher_(luaState) {}

void Ui::Push(std::string_view id) {
  const auto it = cached_.find(id);
  UiPage* page = nullptr;

  if (it != cached_.end()) {
    page = it->second.get();
  } else {
    const std::string xmlPath = MakePagePath(parserCtxt_.assetRoot, id);

    UiPageParseResult result = UiPageParser::Parse(xmlPath, id, parserCtxt_);
    for (const auto& d : result.diagnostics) {
#ifndef __ANDROID__
      std::cout << d.msg << '\n';
#endif
    }
    if (!result.page) return;

    page = result.page.get();
    cached_.emplace(std::string(id), std::move(result.page));
  }

  pages_.emplace_back(page);
  stackView_ = BuildStackView();
  triggerDispatcher_.DispatchPageEvent(*page, UiPageEvent::Open);
}

Ui::StackView Ui::BuildStackView() const {
  StackView view = {};
  for (size_t i = pages_.size(); i-- > 0;) {
    const UiPageProps& props = pages_[i]->GetProps();

    if (!view.inputCaptured && props.input == UiInputMode::Capture) {
      view.inputCaptured = true;
    }
    if (props.type == UiPageType::Screen) {
      view.firstRender = i;
      break;
    }
  }
  return view;
}

void Ui::Pop() {
  if (pages_.empty()) return;
  UiPage* page = pages_.back();
  pages_.pop_back();
  stackView_ = BuildStackView();
  triggerDispatcher_.DispatchPageEvent(*page, UiPageEvent::Close);
}

UiElement* Ui::FindElement(std::string_view id) {
  for (auto it = pages_.rbegin(); it != pages_.rend(); ++it) {
    if (UiElement* e = (*it)->FindById(id)) return e;
  }
  return nullptr;
}

void Ui::Clear() { pages_ = {}; }

void Ui::UpdateLayout() {
  for (size_t i = stackView_.firstRender; i < pages_.size(); ++i) {
    pages_[i]->UpdateLayout(screen_, uiScale_);
  }
}

void Ui::Resize(VkExtent2D extent) {
  glm::vec2 screenSize(extent.width, extent.height);
  screen_ = {glm::vec2(0.0f), screenSize};
  ndcScale_ = 2.0f / screenSize;
  uiScale_ = std::clamp(extent.height / kBaseHeight, kScaleMin, kScaleMax);
  for (auto& it : cached_) {
    it.second->Relayout(screen_, uiScale_);
  }
}

void Ui::Render(VkCommandBuffer cmd, uint32_t currentFrame) {
  if (pages_.empty()) return;

  renderer_.BeginFrame(cmd, currentFrame);
  renderer_.PushConstants(cmd, {ndcScale_});

  for (size_t i = stackView_.firstRender; i < pages_.size(); ++i) {
    pages_[i]->Render(renderer_);
  }
}

bool Ui::IsPushed(std::string_view id) const {
  const auto it = cached_.find(id);
  if (it == cached_.end()) return false;
  const UiPage* page = it->second.get();
  return std::find(pages_.begin(), pages_.end(), page) != pages_.end();
}

UiCameraSwipe Ui::RouteInput(const core::InputState& inputState) {
  std::span<UiPage* const> inputPages = std::span(pages_).subspan(stackView_.firstRender);

  UiCameraSwipe swipe =
      inputRouter_.RouteInput(inputState, inputPages, stackView_.inputCaptured, events_);
  triggerDispatcher_.Dispatch(events_);
  return swipe;
}
}  // namespace gfx