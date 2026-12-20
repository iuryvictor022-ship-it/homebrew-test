#pragma once

#include "voxel/player.hpp"

namespace voxel {

bool remove_targeted_block(Chunk& chunk, const BlockHit& hit);
bool place_block_adjacent(Chunk& chunk, const BlockHit& hit,
                          std::uint8_t block_type);

} // namespace voxel
