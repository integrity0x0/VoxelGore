#include "WorldStreamer.h"

namespace gm {
WorldStreamer::WorldStreamer(ChunkStorage& chunkStorage, Lighting& lighting,
                             BlockManager& blockManager)
    : chunkStorage_(chunkStorage), lighting_(lighting), generator_(blockManager) {}

}  // namespace gm