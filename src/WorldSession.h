#pragma once

#include <memory>
#include <string>

#include "game/entity/HealthSystem.h"
#include "game/World.h"
#include "game/entity/EntityDefinitionRegistry.h"
#include "game/entity/EntityFactory.h"
#include "game/lighting/Lighting.h"
#include "game/physics/CollisionResolver.h"
#include "game/physics/PhysicsSystem.h"
#include "game/voxel/BlockManager.h"
#include "game/Environment.h"
#include "game/WorldStreamer.h"

namespace gm {

class WorldSession {
 public:
  WorldSession(uint32_t width, uint32_t height, uint32_t depth, const std::string& assetsPrefix);

  [[nodiscard]] void Update(float dt);

  [[nodiscard]] void SetVoxel(const glm::ivec3& worldPos, uint16_t voxelId);

  [[nodiscard]] World& GetWorld() { return *world_; }
  [[nodiscard]] const World& GetWorld() const { return *world_; }

  [[nodiscard]] BlockManager& GetBlocks() { return *blockManager_; }
  [[nodiscard]] const BlockManager& blocks() const { return *blockManager_; }

  [[nodiscard]] Lighting& GetLighting() { return *lighting_; }
  [[nodiscard]] const Lighting& GetLighting() const { return *lighting_; }

  [[nodiscard]] CollisionResolver& collision() { return *collisionResolver_; }
  [[nodiscard]] EntityFactory& entities() { return *entityFactory_; }
  [[nodiscard]] gm::ComponentRegistry& components() { return world_->components(); }

  [[nodiscard]] const gm::Environment& GetEnviroment() const { return *enviroment_; }

  [[nodiscard]] ChunkModifications& GetChunkMods() { return *chunkMods_; }
  [[nodiscard]] const ChunkModifications& GetChunkMods() const { return *chunkMods_; }

  [[nodiscard]] WorldStreamer& GetStreamer() { return *streamer_; }
  [[nodiscard]] const WorldStreamer& GetStreamer() const { return *streamer_; }

  static constexpr std::chrono::milliseconds kWorldGenBudget{3};

  static constexpr std::chrono::milliseconds kMeshBuildBudget{2};
 private:
  std::unique_ptr<World> world_;
  std::unique_ptr<BlockManager> blockManager_;
  std::unique_ptr<ChunkModifications> chunkMods_;
  std::unique_ptr<WorldStreamer> streamer_;
  std::unique_ptr<Lighting> lighting_;
  std::unique_ptr<EntityDefinitionRegistry> entityDefs_;
  std::unique_ptr<EntityFactory> entityFactory_;
  std::unique_ptr<CollisionResolver> collisionResolver_;
  std::unique_ptr<PhysicsSystem> physicsSystem_;
  std::unique_ptr<HealthSystem> healthSystem_;
  std::unique_ptr<Environment> enviroment_;
};

}  // namespace gm