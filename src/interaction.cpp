#include "voxel/interaction.hpp"

namespace voxel {

bool remove_targeted_block(Chunk& chunk, const BlockHit& hit) {
    if (hit.x < 0 || hit.x >= Chunk::Width ||
        hit.y < 0 || hit.y >= Chunk::Height ||
        hit.z < 0 || hit.z >= Chunk::Depth ||
        chunk.get(hit.x, hit.y, hit.z) == 0) return false;
    chunk.set(hit.x, hit.y, hit.z, 0);
    return true;
}

bool place_block_adjacent(Chunk& chunk, const BlockHit& hit,
                          std::uint8_t block_type) {
    if (block_type == 0 || hit.distance < 0.0f) return false;
    const int nx = hit.x + static_cast<int>(hit.normal.x);
    const int ny = hit.y + static_cast<int>(hit.normal.y);
    const int nz = hit.z + static_cast<int>(hit.normal.z);
    if (nx < 0 || nx >= Chunk::Width || ny < 0 || ny >= Chunk::Height ||
        nz < 0 || nz >= Chunk::Depth || chunk.get(nx, ny, nz) != 0)
        return false;
    chunk.set(nx, ny, nz, block_type);
    return true;
}

} // namespace voxel
