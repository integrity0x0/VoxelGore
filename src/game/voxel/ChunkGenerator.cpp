#include "ChunkGenerator.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <string_view>

namespace gm {
namespace {

constexpr int32_t kMaxHeight = 199;
constexpr int32_t kSnowLine = 135;

// -----------------------------------------------------------------------------
// Block lookup
// -----------------------------------------------------------------------------

uint16_t RequireId(BlockManager& blocks, std::string_view name) {
  const auto id = blocks.FindId(name);

  if (!id) {
    throw std::runtime_error(std::string("ChunkGenerator: missing block \"") + std::string(name) +
                             "\"");
  }

  return static_cast<uint16_t>(*id);
}

// -----------------------------------------------------------------------------
// Noise
// -----------------------------------------------------------------------------

uint32_t Hash2D(int32_t x, int32_t z) {
  uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(z) * 668265263u;

  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}

float ValueNoise2D(int32_t x, int32_t z) {
  return static_cast<float>(Hash2D(x, z) & 0xFFFFu) / 65535.0f;
}

float SmoothNoise2D(float x, float z) {
  const int32_t x0 = static_cast<int32_t>(std::floor(x));
  const int32_t z0 = static_cast<int32_t>(std::floor(z));

  const float fx = x - static_cast<float>(x0);
  const float fz = z - static_cast<float>(z0);

  const float sx = fx * fx * (3.0f - 2.0f * fx);
  const float sz = fz * fz * (3.0f - 2.0f * fz);

  const float n00 = ValueNoise2D(x0, z0);
  const float n10 = ValueNoise2D(x0 + 1, z0);
  const float n01 = ValueNoise2D(x0, z0 + 1);
  const float n11 = ValueNoise2D(x0 + 1, z0 + 1);

  const float nx0 = n00 + (n10 - n00) * sx;
  const float nx1 = n01 + (n11 - n01) * sx;

  return nx0 + (nx1 - nx0) * sz;
}

float Fbm2D(float x, float z, int32_t octaves) {
  float value = 0.0f;
  float amplitude = 1.0f;
  float frequency = 1.0f;
  float normalization = 0.0f;

  for (int32_t i = 0; i < octaves; ++i) {
    value += SmoothNoise2D(x * frequency, z * frequency) * amplitude;

    normalization += amplitude;
    amplitude *= 0.5f;
    frequency *= 2.0f;
  }

  return value / normalization;
}

// -----------------------------------------------------------------------------
// Ridged noise
// -----------------------------------------------------------------------------

float RidgedNoise2D(float x, float z, int32_t octaves) {
  float value = 0.0f;
  float amplitude = 1.0f;
  float frequency = 1.0f;
  float normalization = 0.0f;

  for (int32_t i = 0; i < octaves; ++i) {
    const float noise = SmoothNoise2D(x * frequency, z * frequency);
    const float ridge = 1.0f - std::abs(noise * 2.0f - 1.0f);

    value += ridge * amplitude;

    normalization += amplitude;
    amplitude *= 0.5f;
    frequency *= 2.0f;
  }

  return value / normalization;
}

float SmoothStep(float edge0, float edge1, float x) {
  const float t = std::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);

  return t * t * (3.0f - 2.0f * t);
}

// -----------------------------------------------------------------------------
// Mountain region mask
// -----------------------------------------------------------------------------

float MountainMask(int32_t worldX, int32_t worldZ) {
  const float x = static_cast<float>(worldX);
  const float z = static_cast<float>(worldZ);

  // Distort the mountain region boundaries.
  const float warpX = (Fbm2D(x * 0.0012f, z * 0.0012f, 3) - 0.5f) * 180.0f;

  const float warpZ = (Fbm2D(x * 0.0012f + 100.0f, z * 0.0012f + 100.0f, 3) - 0.5f) * 180.0f;

  const float region = Fbm2D((x + warpX) * 0.0015f, (z + warpZ) * 0.0015f, 4);

  return SmoothStep(0.39f, 0.64f, region);
}

}  // namespace

// -----------------------------------------------------------------------------
// Construction
// -----------------------------------------------------------------------------

ChunkGenerator::ChunkGenerator(BlockManager& blocks)
    : ids_{
          .air = RequireId(blocks, "air"),
          .grass = RequireId(blocks, "grass"),
          .dirt = RequireId(blocks, "dirt"),
          .stone = RequireId(blocks, "stone"),
          .sand = RequireId(blocks, "sand"),
          .ice = RequireId(blocks, "ice"),
          .snow = RequireId(blocks, "snow"),
          .glass = RequireId(blocks, "glass"),
          .tnt = RequireId(blocks, "tnt"),
          .seaLantern = RequireId(blocks, "sea_lantern"),
          .redLamp = RequireId(blocks, "red_lamp"),
      } {}

// -----------------------------------------------------------------------------
// Terrain noise
// -----------------------------------------------------------------------------

float ChunkGenerator::HeightNoise(int32_t worldX, int32_t worldZ) {
  return Fbm2D(worldX * 0.004f, worldZ * 0.004f, 4);
}

float ChunkGenerator::DetailNoise(int32_t worldX, int32_t worldZ) {
  return Fbm2D(worldX * 0.035f + 100.0f, worldZ * 0.035f + 100.0f, 3);
}

float ChunkGenerator::MountainNoise(int32_t worldX, int32_t worldZ) {
  const float x = static_cast<float>(worldX);
  const float z = static_cast<float>(worldZ);

  // First domain warp: large winding mountain formations.
  const float warpX = (Fbm2D(x * 0.0018f, z * 0.0018f, 4) - 0.5f) * 300.0f;

  const float warpZ = (Fbm2D(x * 0.0018f + 100.0f, z * 0.0018f + 100.0f, 4) - 0.5f) * 300.0f;

  // Second domain warp: additional irregularity.
  const float detailWarpX = (Fbm2D(x * 0.006f + 200.0f, z * 0.006f + 200.0f, 3) - 0.5f) * 65.0f;

  const float detailWarpZ = (Fbm2D(x * 0.006f + 300.0f, z * 0.006f + 300.0f, 3) - 0.5f) * 65.0f;

  const float wx = x + warpX + detailWarpX;
  const float wz = z + warpZ + detailWarpZ;

  // Large mountain ridges.
  const float mainRidges = RidgedNoise2D(wx * 0.006f, wz * 0.006f, 5);

  // Medium-sized ridges.
  const float secondaryRidges = RidgedNoise2D(wx * 0.014f + 50.0f, wz * 0.014f + 50.0f, 4);

  // Small, chaotic rocky formations.
  const float smallRidges = RidgedNoise2D(wx * 0.032f + 150.0f, wz * 0.032f + 150.0f, 3);

  return mainRidges * 0.55f + secondaryRidges * 0.30f + smallRidges * 0.15f;
}

uint32_t ChunkGenerator::Hash(int32_t x, int32_t y, int32_t z) {
  uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u +
               static_cast<uint32_t>(z) * 2147483647u;

  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}

// -----------------------------------------------------------------------------
// Chunk generation
// -----------------------------------------------------------------------------

void ChunkGenerator::GenerateChunk(const glm::ivec3& chunkPos, Chunk& chunk) const {
  const glm::ivec3 origin = chunkPos * static_cast<int32_t>(Chunk::kLength);

  // Shared height function.
  const auto GetHeight = [](int32_t wx, int32_t wz) -> float {
    const float continental = HeightNoise(wx, wz);
    const float detail = DetailNoise(wx, wz);

    const float mountainMask = MountainMask(wx, wz);
    const float ridges = MountainNoise(wx, wz);

    // Narrower and sharper mountain peaks.
    const float peakShape = std::pow(ridges, 4.0f);

    // Additional high-frequency variation.
    const float roughness = Fbm2D(wx * 0.025f + 400.0f, wz * 0.025f + 400.0f, 3);

    // Rolling lowlands and hills.
    const float baseHeight = 20.0f + continental * 11.0f + detail * 3.0f;

    // Irregular mountain mass.
    const float mountainHeight = mountainMask * (12.0f + peakShape * (135.0f + roughness * 15.0f));

    return baseHeight + mountainHeight;
  };

  for (int32_t lz = 0; lz < static_cast<int32_t>(Chunk::kLength); ++lz) {
    for (int32_t lx = 0; lx < static_cast<int32_t>(Chunk::kLength); ++lx) {
      const int32_t wx = origin.x + lx;
      const int32_t wz = origin.z + lz;

      // -----------------------------------------------------------------------
      // Height
      // -----------------------------------------------------------------------

      const float rawHeight = GetHeight(wx, wz);

      const int32_t surfaceY = std::clamp(static_cast<int32_t>(rawHeight), 4, kMaxHeight);

      // -----------------------------------------------------------------------
      // Slope
      // -----------------------------------------------------------------------

      const float heightX = GetHeight(wx + 1, wz);
      const float heightZ = GetHeight(wx, wz + 1);

      const float slopeX = std::abs(rawHeight - heightX);
      const float slopeZ = std::abs(rawHeight - heightZ);

      const float slope = std::max(slopeX, slopeZ);

      // -----------------------------------------------------------------------
      // Biomes and materials
      // -----------------------------------------------------------------------

      const float mountainMask = MountainMask(wx, wz);

      const bool beach = surfaceY <= seaLevel_ + 2;
      const bool snowy = mountainMask > 0.15f && surfaceY >= kSnowLine;

      // Rocky terrain starts lower and follows irregular slopes.
      const bool rocky = (mountainMask > 0.18f && surfaceY > 42) || slope > 1.5f;

      // -----------------------------------------------------------------------
      // Vertical voxel generation
      // -----------------------------------------------------------------------

      for (int32_t ly = 0; ly < static_cast<int32_t>(Chunk::kLength); ++ly) {
        const int32_t wy = origin.y + ly;

        Voxel v{ids_.air};

        if (wy > surfaceY) {
          // Air.
        } else if (wy == surfaceY) {
          // Surface layer.
          if (beach) {
            v.id = ids_.sand;
          } else if (snowy) {
            v.id = ids_.snow;
          } else if (rocky) {
            v.id = ids_.stone;
          } else {
            v.id = ids_.grass;
          }
        } else if (wy >= surfaceY - 5 && !rocky && !snowy) {
          // Deeper soil layer under ordinary terrain.
          v.id = beach ? ids_.sand : ids_.dirt;
        } else {
          // Stone starts deeper under normal terrain
          // and immediately under rocky/snowy mountain surfaces.
          v.id = ids_.stone;

          const uint32_t h = Hash(wx, wy, wz);

          if (h % 6000u == 0u && wy >= surfaceY / 2) {
            v.id = ids_.seaLantern;
          } else if (h % 16000u == 1u) {
            v.id = ids_.redLamp;
          } else if (h % 20000u == 2u) {
            v.id = ids_.tnt;
          } else if (h % 24000u == 3u) {
            v.id = ids_.glass;
          }
        }

        chunk.SetVoxel({lx, ly, lz}, v);
      }
    }
  }
}

}  // namespace gm
