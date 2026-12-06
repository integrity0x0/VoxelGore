#pragma once

#include "entity/ComponentRegistry.h"
#include "entity/EntityManager.h"
#include "voxel/ChunkStorage.h"

namespace gm {

class World {
 public:
  World(const glm::uvec3& size) : chunks_(size) {}

  Entity CreateEntity() { return entityManager_.CreateEntity(); }

  void DestroyEntity(Entity entity) {
    if (!entityManager_.IsAlive(entity)) return;
    registry_.DestroyEntity(entity.id);
    entityManager_.DestroyEntity(entity);
  }

  [[nodiscard]] ChunkStorage::Delta MoveCenterTo(const glm::ivec3 newOrigin) {
    return chunks_.MoveCenterTo(newOrigin);
  }

  bool IsAlive(Entity entity) const { return entityManager_.IsAlive(entity); }
  EntityManager& entities() { return entityManager_; }
  const EntityManager& entities() const { return entityManager_; }
  ComponentRegistry& components() { return registry_; }
  ChunkStorage& GetChunks() { return chunks_; }
  const ChunkStorage& GetChunks() const { return chunks_; }

 private:
  EntityManager entityManager_;
  ComponentRegistry registry_;
  ChunkStorage chunks_;
};

}  // namespace gm