#include "WorldSession.h"

#include <chrono>

#include "core/PathPrefixes.h"

namespace gm {

WorldSession::WorldSession(uint32_t width, uint32_t height, uint32_t depth,
                           const std::string& assetsPrefix) {
  world_ = std::make_unique<World>(glm::uvec3(width, height, depth));

  entityDefs_ = std::make_unique<EntityDefinitionRegistry>();
  entityFactory_ =
      std::make_unique<EntityFactory>(world_->entities(), world_->components(), *entityDefs_);

  blockManager_ = std::make_unique<BlockManager>();
  blockManager_->LoadDirectory(assetsPrefix + "blocks");

  chunkMods_ = std::make_unique<ChunkModifications>();

<<<<<<< HEAD
  for (auto& it : world_->GetChunks()) {
    worldGenerator_->GenerateChunk(*it.second.get());
  }
=======
  lighting_ = std::make_unique<Lighting>(world_->GetChunks(), *blockManager_, *chunkMods_);
>>>>>>> 677bb53 (endless world)

  streamer_ =
      std::make_unique<WorldStreamer>(world_->GetChunks(), *lighting_, *chunkMods_, *blockManager_);

  collisionResolver_ = std::make_unique<CollisionResolver>(world_->GetChunks(), *blockManager_);
  physicsSystem_ = std::make_unique<PhysicsSystem>(*collisionResolver_);
  healthSystem_ = std::make_unique<HealthSystem>();

  enviroment_ = std::make_unique<Environment>();

  entityDefs_->Register(assetsPrefix + "entities/barrel.json");
  entityDefs_->Register(assetsPrefix + "entities/integrity.json");
}

void WorldSession::Update(float dt) {
  streamer_->Update(util::Deadline(std::chrono::milliseconds(4)));
  healthSystem_->Update(world_->components(), *world_, dt);
  physicsSystem_->Update(world_->components(), dt);
  enviroment_->Update(dt);
}

void WorldSession::SetVoxel(const glm::ivec3& worldPos, uint16_t voxelId) {
  const auto t0 = std::chrono::high_resolution_clock::now();

  Voxel v{};
  v.id = voxelId;
  world_->GetChunks().SetVoxel(worldPos, v);

  const auto t1 = std::chrono::high_resolution_clock::now();
  lighting_->OnVoxelSet(worldPos, {voxelId});
  const auto t2 = std::chrono::high_resolution_clock::now();

}

}  // namespace gm