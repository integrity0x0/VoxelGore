#include "ChunkRenderer.h"

#include <cassert>
#include <cstring>

#include "../../../core/PathPrefixes.h"
#include "glm/gtc/matrix_transform.hpp"

namespace gfx {

namespace {

class NearerToCamera {
 public:
  explicit NearerToCamera(const glm::vec3& cameraChunk) : cameraChunk_(cameraChunk) {}

  bool operator()(const glm::ivec3& a, const glm::ivec3& b) const {
    return Distance2(a) < Distance2(b);
  }

 private:
  float Distance2(const glm::ivec3& chunkPos) const {
    return glm::distance2(glm::vec3(chunkPos) + 0.5f, cameraChunk_);
  }

  glm::vec3 cameraChunk_;
};

struct TranslucentItem {
  TranslucentMesh* mesh;
  ChunkMeshSet* meshSet;
  float dist2;
};

bool FartherFirst(const TranslucentItem& a, const TranslucentItem& b) { return a.dist2 > b.dist2; }

}  // namespace

ChunkRenderer::ChunkRenderer(const vkcore::Device& device, vkcore::TransferContext& transferCtxt,
                             const vkcore::DeviceQueue& graphicsQueue,
                             vkcore::MemoryAllocator& memoryAllocator,
                             const vkcore::RenderPass& renderPass,
                             const GameDataBinding& gameDataBinding,
                             const ShadowContext* shadowCtxt, const ShaderCompiler& shaderCompiler,
                             const gm::ChunkStorage& chunks, gm::ChunkModifications& modifications,
                             const gm::WorldStreamer& streamer, const gm::Lighting& lighting,
                             const gm::BlockManager& blockManager, uint32_t framesCount)
    : device_(device),
      transferCtxt_(&transferCtxt),
      graphicsQueue_(&graphicsQueue),
      shadowCtxt_(shadowCtxt),
      blockRenderData_(std::make_unique<BlockRenderData>(blockManager, device, transferCtxt,
                                                         memoryAllocator, framesCount)),
      chunks_(&chunks),
      modifications_(&modifications),
      streamer_(&streamer),
      meshBuilder_(device, lighting, blockManager, *blockRenderData_, framesCount),
      meshes_(chunks.GetSize(), chunks.GetMin()),
      meshGraveyard_(framesCount),
      framesInFlightCount_(framesCount) {
  if (shadowCtxt) {
    pipelines_ = std::make_unique<ChunkRenderPipelines>(
        device_, renderPass.GetHandle(), gameDataBinding, &shadowCtxt->GetDescriptorSetLayout(),
        blockRenderData_->GetDescriptorSetLayout(), shaderCompiler);
    shadowPipelines_ = std::make_unique<ChunkShadowPipelines>(
        device_, shadowCtxt->pass(), gameDataBinding, blockRenderData_->GetDescriptorSetLayout(),
        shaderCompiler);
  } else {
    pipelines_ = std::make_unique<ChunkRenderPipelines>(
        device_, renderPass.GetHandle(), gameDataBinding, nullptr,
        blockRenderData_->GetDescriptorSetLayout(), shaderCompiler);
  }
}

ChunkRenderer::~ChunkRenderer() = default;

void ChunkRenderer::UpdateDirty(VkCommandBuffer cmd, uint32_t currentFrameInFlight,
                                const glm::vec3& cameraPos, const util::Deadline& deadline) {
  meshGraveyard_[currentFrameInFlight].clear();

  if (meshes_.GetMin() != chunks_->GetMin()) {
    ChunkMeshStorage::Delta delta = meshes_.MoveTo(chunks_->GetMin());
    for (auto& [pos, set] : delta.evicted) {
      if (set) meshGraveyard_[currentFrameInFlight].push_back(std::move(set));
    }
  }

  todo_.clear();
  stale_.clear();
  for (const glm::ivec3& pos : modifications_->GetDirty()) {
    if (!chunks_->IsLoaded(pos)) {
      stale_.push_back(pos);
    } else if (streamer_->IsMeshable(pos)) {
      todo_.push_back(pos);
    }
  }

  for (const glm::ivec3& pos : stale_) {
    modifications_->Erase(pos);
  }

  if (todo_.empty()) return;

  const glm::vec3 cameraChunk = cameraPos / static_cast<float>(gm::Chunk::kLength);
  std::sort(todo_.begin(), todo_.end(), NearerToCamera(cameraChunk));

  ChunkMeshBuilder::BuildResult result;
  meshBuilder_.BuildMeshes(cmd, currentFrameInFlight, todo_, *chunks_, meshes_, deadline, result);

  for (const glm::ivec3& pos : result.built) {
    modifications_->Erase(pos);
  }

  for (std::unique_ptr<ChunkMeshSet>& set : result.retired) {
    meshGraveyard_[currentFrameInFlight].push_back(std::move(set));
  }
}

void ChunkRenderer::RenderShadow(VkCommandBuffer cmd, uint32_t currentFrame) {
  const vkcore::DescriptorSet& set = blockRenderData_->GetDescriptorSet(currentFrame);
  set.Bind(cmd, GetPipelineLayout().GetHandle(), kBlockRenderDataSetIndex);

  const util::IBox box = meshes_.GetWindow().MakeBox();

  shadowPipelines_->Bind(cmd, ShadowLayer::Solid);
  for (const glm::ivec3& pos : box) {
    const std::unique_ptr<ChunkMeshSet>& meshSet = meshes_[pos];
    if (!meshSet || !meshSet->solid) continue;

    meshSet->solid->Bind(cmd);
    meshSet->solid->Draw(cmd);
  }

  shadowPipelines_->Bind(cmd, ShadowLayer::Cutout);
  for (const glm::ivec3& pos : box) {
    const std::unique_ptr<ChunkMeshSet>& meshSet = meshes_[pos];
    if (!meshSet || !meshSet->cutout) continue;

    meshSet->cutout->Bind(cmd);
    meshSet->cutout->Draw(cmd);
  }
}

void ChunkRenderer::UpdateRevealFade(VkCommandBuffer cmd, float dt, ChunkMeshSet& meshSet) {
  if (updatedRevealSets_.insert(&meshSet).second && meshSet.reveal.enabled) {
    meshSet.reveal.t = std::min(meshSet.reveal.t + dt / kRevealTime, 1.0f);
    if (meshSet.reveal.t >= 1.0f) {
      meshSet.reveal.enabled = false;
    }
  }

  const float t = meshSet.reveal.enabled ? meshSet.reveal.t : 1.0f;
  if (hasLastRevealT_ && lastRevealT_ == t) return;

  const PushConstant pushConstant{.revealY = t};
  pipelines_->GetPipelineLayout().PushConstants(cmd, VK_SHADER_STAGE_VERTEX_BIT, pushConstant);
  lastRevealT_ = t;
  hasLastRevealT_ = true;
}

void ChunkRenderer::Render(VkCommandBuffer cmd, float dt, uint32_t currentFrame,
                           const glm::vec3& cameraPos, RenderLayer renderLayer) {
  hasLastRevealT_ = false;
  if (renderLayer == RenderLayer::Solid) {
    updatedRevealSets_.clear();
  }

  blockRenderData_->Update(dt, currentFrame);

  const vkcore::DescriptorSet& set = blockRenderData_->GetDescriptorSet(currentFrame);
  set.Bind(cmd, GetPipelineLayout().GetHandle(), kBlockRenderDataSetIndex);

  if (shadowCtxt_) {
    shadowCtxt_->GetDescriptorSet().Bind(cmd, GetPipelineLayout().GetHandle(), 2);
  }

  util::IBox box = meshes_.GetWindow().MakeBox();

  switch (renderLayer) {
    //case RenderLayer::Solid: {
    //  RenderLayer boundLayer = RenderLayer::Count;

    //  for (const glm::ivec3& pos : box) {
    //    std::unique_ptr<ChunkMeshSet>& meshSet = meshes_[pos];
    //    if (!meshSet || !meshSet->solid) continue;

    //    UpdateRevealFade(cmd, dt, *meshSet);

    //    const RenderLayer pipelineLayer =
    //        meshSet->reveal.enabled ? RenderLayer::Cutout : RenderLayer::Solid;
    //    if (pipelineLayer != boundLayer) {
    //      pipelines_->Bind(cmd, pipelineLayer);
    //      boundLayer = pipelineLayer;
    //    }

    //    meshSet->solid->Bind(cmd);
    //    meshSet->solid->Draw(cmd);
    //  }

    //  break;
    //}
    //
    case RenderLayer::Solid: {
      pipelines_->Bind(cmd, RenderLayer::Cutout);

      for (const glm::ivec3& pos : box) {
        const std::unique_ptr<ChunkMeshSet>& meshSet = meshes_[pos];
        if (!meshSet || !meshSet->solid) continue;

        UpdateRevealFade(cmd, dt, *meshSet);
        meshSet->solid->Bind(cmd);
        meshSet->solid->Draw(cmd);
      }

      break;
    }

    case RenderLayer::Cutout: {
      pipelines_->Bind(cmd, RenderLayer::Cutout);

      for (const glm::ivec3& pos : box) {
        const std::unique_ptr<ChunkMeshSet>& meshSet = meshes_[pos];
        if (!meshSet || !meshSet->cutout) continue;

        UpdateRevealFade(cmd, dt, *meshSet);
        meshSet->cutout->Bind(cmd);
        meshSet->cutout->Draw(cmd);
      }

      break;
    }

    case RenderLayer::Translucent: {
      std::vector<TranslucentItem> items;

      for (const glm::ivec3& pos : box) {
        const std::unique_ptr<ChunkMeshSet>& meshSet = meshes_[pos];
        if (!meshSet || !meshSet->translucent) continue;

        const glm::vec3 center = (glm::vec3(pos) + 0.5f) * static_cast<float>(gm::Chunk::kLength);

        items.push_back({&*meshSet->translucent, meshSet.get(), glm::distance2(cameraPos, center)});
      }

      std::sort(items.begin(), items.end(), FartherFirst);

      pipelines_->Bind(cmd, RenderLayer::Translucent);

      for (TranslucentItem& item : items) {
        UpdateRevealFade(cmd, dt, *item.meshSet);
        item.mesh->Sort(currentFrame, cameraPos);
        item.mesh->Draw(cmd, currentFrame);
      }

      break;
    }
    default: {
      throw std::runtime_error("ChunkRenderer: Render: Invalid render layer");
    }
  }
}
}  // namespace gfx