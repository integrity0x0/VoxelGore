#pragma once

#include <algorithm>
#include <glm/glm.hpp>
#include <glm/gtx/norm.hpp>
#include <limits>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../../../game/WorldStreamer.h"
#include "../../../game/voxel/BlockManager.h"
#include "../../../game/voxel/ChunkModifications.h"
#include "../../../game/voxel/ChunkStorage.h"
#include "../../../util/Deadline.h"
#include "../../../vkcore/pipeline/GraphicsPipelineCreator.h"
#include "../../../vkcore/pipeline/PipelineLayout.h"
#include "../../../vkcore/pipeline/RenderPass.h"
#include "../../../vkcore/resource/Buffer.h"
#include "../../../vkcore/resource/DescriptorPool.h"
#include "../../../vkcore/resource/SampledTexture.h"
#include "../../../vkcore/resource/Sampler.h"
#include "../../render/block/BlockRenderData.h"
#include "../GameDataBinding.h"
#include "../shadow/ShadowContext.h"
#include "ChunkMeshBuilder.h"
#include "ChunkMeshStorage.h"
#include "ChunkRenderPipelines.h"
#include "ChunkShadowPipelines.h"

namespace gfx {

class ChunkRenderer {
 public:
  ChunkRenderer(const vkcore::Device& device, vkcore::TransferContext& transferCtxt,
                const vkcore::DeviceQueue& graphicsQueue, vkcore::MemoryAllocator& memoryAllocator,
                const vkcore::RenderPass& renderPass, const GameDataBinding& gameDataBinding,
                const ShadowContext* shadowCtxt, const ShaderCompiler& shaderCompiler,
                const gm::ChunkStorage& chunks, gm::ChunkModifications& modifications,
                const gm::WorldStreamer& streamer, const gm::Lighting& lighting,
                const gm::BlockManager& blockManager, uint32_t framesCount);

  ~ChunkRenderer();

  void UpdateDirty(VkCommandBuffer cmd, uint32_t currentFrame, const glm::vec3& cameraPos,
                   const util::Deadline& deadline);

  void Render(VkCommandBuffer cmd, float dt, uint32_t currentFrame, const glm::vec3& cameraPos,
              RenderLayer renderLayer);
  void RenderShadow(VkCommandBuffer cmd, uint32_t currentFrame);
  Atlas& GetAtlas() { return blockRenderData_->GetAtlas(); }

  BlockRenderData& GetBlockRenderData() { return *blockRenderData_; }

  const vkcore::PipelineLayout& GetPipelineLayout() { return pipelines_->GetPipelineLayout(); }

 private:
  struct PushConstant {
    float revealY;
  };

  void UpdateRevealFade(VkCommandBuffer cmd, float dt, ChunkMeshSet& meshSet);

 private:
  uint32_t kBlockRenderDataSetIndex = 1u;
  const vkcore::Device& device_;
  vkcore::TransferContext* transferCtxt_;
  const vkcore::DeviceQueue* graphicsQueue_;
  const ShadowContext* shadowCtxt_;
  std::unique_ptr<BlockRenderData> blockRenderData_;

  std::unique_ptr<ChunkRenderPipelines> pipelines_;
  std::unique_ptr<ChunkShadowPipelines> shadowPipelines_;
  const gm::ChunkStorage* chunks_;
  gm::ChunkModifications* modifications_;
  const gm::WorldStreamer* streamer_;
  ChunkMeshBuilder meshBuilder_;
  ChunkMeshStorage meshes_;

  std::vector<std::vector<std::unique_ptr<ChunkMeshSet>>> meshGraveyard_;

  std::vector<glm::ivec3> todo_;
  std::vector<glm::ivec3> stale_;

  uint32_t framesInFlightCount_ = 0;

  static constexpr float kRevealTime = 0.5f;

  bool hasLastRevealT_ = false; 
  float lastRevealT_ = 0.0f;
  std::unordered_set<ChunkMeshSet*> updatedRevealSets_; // TODO: костыли матери габена
};

}  // namespace gfx