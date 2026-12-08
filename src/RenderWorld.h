#pragma once

#include <array>
#include <memory>
#include <string>

#include "core/Camera.h"
#include "gfx/render/GameDataBinding.h"
#include "gfx/common/mesh/ModelCache.h"
#include "gfx/render/model/ModelPipeline.h"
#include "gfx/render/model/ModelRenderer.h"
#include "gfx/render/entity/EntityRenderSystem.h"
#include "gfx/render/billboard/BillboardRenderer.h"
#include "gfx/render/chunk/ChunkRenderer.h"
#include "gfx/render/particle/ParticleEngine.h"
#include "gfx/render/skybox/SkyboxRenderer.h"
#include "gfx/common/texture/Skybox.h"
#include "gfx/common/texture/TextureManager.h"
#include "gfx/common/shader/ShaderCompiler.h"
#include "gfx/Settings.h"
#include "gfx/render/shadow/ShadowContext.h"
#include "gfx/render/ui/UiLibrary.h"
#include "gfx/render/ui/Ui.h"
#include "gfx/render/block/BlockPreviewRenderer.h"
#include "gfx/common/font/FontManager.h"

class Engine;

namespace gm {
class WorldSession;
}

namespace gfx {

class RenderWorld {
 public:
  RenderWorld(Engine& engine, gm::WorldSession& session, script::LuaState& luaState, const std::string& assetsPrefix);

  void UpdateDirty(VkCommandBuffer cmd, uint32_t frameIndex, const core::Camera& camera,
                   const util::Deadline& deadline);
  void UpdateParticles(float dt, uint32_t frameIndex);
  void UpdateGameData(uint32_t frameIndex, const core::Camera& camera, float screenW,
                      float screenH, const gm::Environment& enviroment);

  void Render(VkCommandBuffer cmd, float dt, uint32_t frameIndex, const core::Camera& camera);
  void RenderShadowPass(VkCommandBuffer cmd, uint32_t frameIndex);

  ChunkRenderer& GetChunks() { return *chunkRenderer_; }
  ParticleEngine& GetParticles() { return *particleEngine_; }
  TextureManager& GetTextures() { return *textureManager_; }
  GameDataBinding& GetGameData() { return *gameDataBinding_; }

  Atlas& GetBlockAtlas() { return chunkRenderer_->GetAtlas(); }

  ShaderCompiler& GetShaderCompiler() { return *shaderCompiler_; }
  const ShaderCompiler& GetShaderCompiler() const { return *shaderCompiler_; }

  void CollectEntities(uint32_t frameIndex);

  void SetSlotBlock(UiElement& cell, uint32_t blockId);
  void FillInventory(); 

  gfx::Ui& GetUi() { return *ui_; }

  UiGrid* GetHotbar() { return hotbar_; }
  UiBar* GetHpBar() { return hpBar_; }
  UiText* GetHpText() { return hpBarText_; }
 private:
  static inline std::string kBlankTexturePath = core::kAssetsPrefix + "images/blank.png";
  static constexpr std::string_view kBlankTextureKey = "blank";
  Engine* engine_;
  gm::WorldSession* session_;
  std::unique_ptr<ShaderCompiler> shaderCompiler_;
  std::unique_ptr<GameDataBinding> gameDataBinding_;
  std::unique_ptr<TextureManager> textureManager_;
  std::unique_ptr<BlockPreviewRenderer> blockPreviewRenderer_;
  std::unique_ptr<ShadowContext> shadowCtxt_;
  std::unique_ptr<ChunkRenderer> chunkRenderer_;
  std::unique_ptr<gfx::Atlas> billboardsAtlas_;
  std::unique_ptr<BillboardRenderer> billboardRenderer_;
  BillboardRenderBucket* generalBucket_ = nullptr;
  BillboardRenderBucket* blockBucket_ = nullptr;
  std::unique_ptr<ParticleEngine> particleEngine_;
  std::unique_ptr<ModelCache> modelCache_;
  std::unique_ptr<ModelRenderer> modelRenderer_;
  std::unique_ptr<EntityRenderSystem> entityRenderSystem_;
  std::unique_ptr<SkyboxRenderer> skyboxRenderer_;
  std::unique_ptr<Sky> sky_; 
  std::unique_ptr<MaterialManager> materialManager_;
  FreeTypeLibrary ftLib_;
  std::unique_ptr<FontManager> fontManager_;
  std::unique_ptr<Ui> ui_;
  std::unique_ptr<UiLibrary> uiLib_;
  UiBar* hpBar_ = nullptr;
  UiText* hpBarText_ = nullptr;
  UiGrid* hotbar_ = nullptr;
};

}  // namespace gfx