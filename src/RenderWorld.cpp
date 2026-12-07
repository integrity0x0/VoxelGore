#include "RenderWorld.h"

#include <charconv>

#include "Engine.h"
#include "core/PathPrefixes.h"
#include "WorldSession.h"
#include "FrameProfiler.h"

namespace gfx {

namespace {

static std::optional<uint32_t> ParseBlockIdFromPreviewSuffix(std::string_view remainder) {
  auto dot = remainder.find('.');
  if (dot == std::string_view::npos) return std::nullopt;
  if (remainder.substr(dot + 1) != "preview") return std::nullopt;

  uint32_t id;
  auto [ptr, ec] = std::from_chars(remainder.data(), remainder.data() + dot, id);
  return ec == std::errc{} ? std::optional(id) : std::nullopt;
}
}  // namespace

RenderWorld::RenderWorld(Engine& engine, gm::WorldSession& session, script::LuaState& luaState,
                         const std::string& assetsPrefix)
    : engine_(&engine), session_(&session) {
  const auto& device = engine.getDevice();
  auto& memoryAllocator = engine.memoryAllocator();

  shaderCompiler_ = std::make_unique<ShaderCompiler>(assetsPrefix);

  gameDataBinding_ = std::make_unique<GameDataBinding>(device, engine.GetBufferAllocator(),
                                                       engine.GetFramesCount());

  textureManager_ =
      std::make_unique<TextureManager>(device, engine.GetTransferContext(), memoryAllocator);

  

  shadowCtxt_ = std::make_unique<ShadowContext>(device, memoryAllocator);
  shaderCompiler_->AddDefinition("SHADOWS_ENABLED", "1");

  skyboxRenderer_ = std::make_unique<SkyboxRenderer>(
      device, engine.GetBufferAllocator(), engine.GetTransferContext(), engine.GetRenderPass(),
      *gameDataBinding_, *shaderCompiler_);

  sky_ = std::make_unique<Sky>(Sky::Load(device, engine.GetTransferContext(), memoryAllocator,
                                         skyboxRenderer_->descriptorPool(),
                                      skyboxRenderer_->GetDescriptorSetLayout(), assetsPrefix)
                                   .value());

  modelCache_ =
      std::make_unique<ModelCache>(device, engine.GetTransferContext(), engine.GetBufferAllocator(),
                                   *textureManager_, engine.GetFramesCount());

  modelRenderer_ =
      std::make_unique<ModelRenderer>(device, engine.GetBufferAllocator(), engine.GetRenderPass(),
                                      *gameDataBinding_, modelCache_->materialSetLayout(),
                                      shadowCtxt_.get(), *shaderCompiler_, engine.GetFramesCount());

  chunkRenderer_ = std::make_unique<ChunkRenderer>(
      device, engine.GetTransferContext(), engine.getGraphicsQueue(), memoryAllocator,
      engine.GetRenderPass(), *gameDataBinding_, shadowCtxt_.get(), *shaderCompiler_,
      session.GetWorld().GetChunks(), session.GetChunkMods(), session.GetStreamer(),
      session.GetLighting(), session.GetBlocks(), engine.GetFramesCount());

  blockPreviewRenderer_ = std::make_unique<gfx::BlockPreviewRenderer>(
      device, engine_->getCommandPool(), engine_->getGraphicsQueue(), engine_->memoryAllocator(),
      *shaderCompiler_, chunkRenderer_->GetBlockRenderData());

  textureManager_->AddResolver(
      "blocks.", [this](std::string_view remainder) -> std::optional<vkcore::SampledTexture> {
        const auto id = ParseBlockIdFromPreviewSuffix(remainder);
        if (!id) return std::nullopt;
        return blockPreviewRenderer_->Render(*id);
      });

  billboardRenderer_ = std::make_unique<BillboardRenderer>(device, engine.GetRenderPass(),
                                                           *gameDataBinding_, *shaderCompiler_);

  billboardsAtlas_ = std::make_unique<Atlas>(device, engine.GetTransferContext(), memoryAllocator,
                                             glm::ivec2{4096, 4096}, 4);
  if (!billboardsAtlas_->Load(kBlankTexturePath, kBlankTextureKey))
    throw std::runtime_error("Unable to load blank texture: " + kBlankTexturePath);

  generalBucket_ = &billboardRenderer_->CreateBucket(engine.GetBufferAllocator(), *billboardsAtlas_,
                                                     engine.GetFramesCount());
  blockBucket_ = &billboardRenderer_->CreateBucket(
      engine.GetBufferAllocator(), chunkRenderer_->GetAtlas(), engine.GetFramesCount());

  particleEngine_ = std::make_unique<ParticleEngine>(
      *billboardsAtlas_, chunkRenderer_->GetBlockRenderData(), session.GetBlocks(),
      session.GetWorld().GetChunks(), session.GetLighting(), session.GetEnviroment(),
      *generalBucket_, *blockBucket_);

  entityRenderSystem_ = std::make_unique<EntityRenderSystem>(*modelCache_, *billboardsAtlas_);
  materialManager_ = std::make_unique<MaterialManager>(device, *textureManager_);

  fontManager_ = std::make_unique<FontManager>(device, memoryAllocator, engine.GetTransferContext(),
                                               *materialManager_, ftLib_);

  ui_ =
      std::make_unique<Ui>(device, engine.GetBufferAllocator(), engine.GetRenderPass(),
                             *shaderCompiler_, luaState, *materialManager_,
                             *fontManager_, engine.GetFramesCount());

  uiLib_ = std::make_unique<UiLibrary>(UiLibrary::Context(luaState, *ui_));
  ui_->Resize(engine.extent());
  ui_->Push("hud");

  if (auto* el = ui_->FindElement("hpBar")) {
    if (el->GetNodeType() == UiElementType::Bar) {
      hpBar_ = reinterpret_cast<UiBar*>(el);
    }
  }

  if (auto* el = ui_->FindElement("hpBarText")) {
    if (el->GetNodeType() == UiElementType::Text) {
      hpBarText_ = reinterpret_cast<UiText*>(el);
    }
  }

  if (auto* el = ui_->FindElement("hotbar")) {
    if (el->GetNodeType() == UiElementType::Grid) {
      hotbar_ = reinterpret_cast<UiGrid*>(el);
    }
  }

#ifdef __ANDROID__
  ui_->Push("control_android");
#endif

  ui_->Push("msgbox");
}

void RenderWorld::UpdateDirty(VkCommandBuffer cmd, const core::Camera& camera, uint32_t frameIndex) {
  chunkRenderer_->UpdateDirty(cmd, frameIndex, camera.GetPos(),
                              util::Deadline(std::chrono::milliseconds(4)));
}

void RenderWorld::UpdateParticles(float dt, uint32_t frameIndex) {
  particleEngine_->Update(dt, frameIndex);
}

void RenderWorld::SetSlotBlock(UiElement& cell, uint32_t blockId) {
  const auto children = cell.GetChildren();
  if (children.empty() || children[0]->GetNodeType() != UiElementType::Image) return;
  auto* icon = static_cast<UiImage*>(children[0].get());

  if (blockId == 0) {
    icon->SetVisible(false);
    return;
  }

  const std::string key = "blocks." + std::to_string(blockId) + ".preview";
  const MaterialId material = materialManager_->Require(key);
  if (material == kInvalidMaterialId) return;

  icon->SetSrc(
      UiTextureRegion{material, {.min = glm::vec2(0.0f), .max = glm::vec2(1.0f), .arrayLayer = 0}});
  icon->SetVisible(true);
}

void RenderWorld::FillInventory() {
  auto* element = ui_->FindElement("inventory");
  if (!element || element->GetNodeType() != UiElementType::Grid) return;
  auto* grid = static_cast<UiGrid*>(element);

  const gm::BlockManager& blocks = session_->GetBlocks();
  const int columns = static_cast<int>(grid->GetColumns());

  for (uint32_t id = 1; id < blocks.GetBlockCount(); ++id) {
    const int index = static_cast<int>(id) - 1;
    UiElement* cell = grid->GetCell({index % columns, index / columns});
    if (!cell) break;
    SetSlotBlock(*cell, id);
  }
}

void RenderWorld::UpdateGameData(uint32_t frameIndex, const core::Camera& camera, float screenW,
                                 float screenH, const gm::Environment& enviroment) {
  glm::mat4 view = camera.GetView();
  glm::mat4 proj = glm::perspective(glm::radians(45.0f), screenW / screenH, 0.1f, 500.0f);
  proj[1][1] *= -1;

  const glm::vec3 sunDir = glm::normalize(glm::vec3(-0.6f, -0.35f, -0.5f)); 

  shadowCtxt_->UpdateLightMatrix(sunDir, camera.GetPos());

  UniformGameData data = {};
  data.proj = proj;
  data.view = view;
  data.projView = proj * view;
  data.cameraPos = camera.GetPos();
  data.cameraDir = camera.GetForward();
  data.ambientColor = enviroment.GetColor();
  data.skyWeights = glm::vec4(enviroment.GetSkyWeights(), 0.0f);
  data.fogDensity = 0.015f;
  data.lightProjView = shadowCtxt_->lightViewProj();
  data.lightDir = shadowCtxt_->lightDir();

  gameDataBinding_->Update(frameIndex, data);
}

void RenderWorld::Render(VkCommandBuffer cmd, float dt, uint32_t frameIndex,
                         const core::Camera& camera) {
  gameDataBinding_->Bind(cmd, frameIndex);

    { VG_PROF_SCOPE("  chunks.solid+cutout");
        chunkRenderer_->Render(cmd, dt, frameIndex, camera.GetPos(), RenderLayer::Solid);
        chunkRenderer_->Render(cmd, dt, frameIndex, camera.GetPos(), RenderLayer::Cutout); }

    { VG_PROF_SCOPE("  billboards.solid+cutout");
        billboardRenderer_->Render(cmd, camera.GetPos(), RenderLayer::Solid, frameIndex);
        billboardRenderer_->Render(cmd, camera.GetPos(), RenderLayer::Cutout, frameIndex); }

    { VG_PROF_SCOPE("  models");
        modelRenderer_->Render(cmd, frameIndex); }

    { VG_PROF_SCOPE("  skybox");
        skyboxRenderer_->BindPipeline(cmd);
        skyboxRenderer_->Draw(cmd, *sky_); }

    { VG_PROF_SCOPE("  translucent");
        chunkRenderer_->Render(cmd, dt, frameIndex, camera.GetPos(), RenderLayer::Translucent);
        billboardRenderer_->Render(cmd, camera.GetPos(), RenderLayer::Translucent, frameIndex); }

    { VG_PROF_SCOPE("  ui.Render");
        ui_->Render(cmd, frameIndex); }
}

void RenderWorld::RenderShadowPass(VkCommandBuffer cmd, uint32_t frameIndex) {
  gameDataBinding_->Bind(cmd, frameIndex);
  if (shadowCtxt_) {
    shadowCtxt_->Begin(cmd);
    modelRenderer_->RenderShadow(cmd, frameIndex);
    chunkRenderer_->RenderShadow(cmd, frameIndex);
    shadowCtxt_->End(cmd);
  }
}

void RenderWorld::CollectEntities(uint32_t frameIndex) {
  entityRenderSystem_->Render(session_->components(), *modelRenderer_, *particleEngine_, *generalBucket_,
                              session_->GetWorld(), session_->GetLighting(), session_->GetEnviroment(),
                              frameIndex);
  modelRenderer_->UploadInstances(frameIndex);
}

}  // namespace gfx