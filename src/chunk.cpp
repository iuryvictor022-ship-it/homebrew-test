#include "voxel/chunk.hpp"

#include <stdexcept>

namespace voxel {

Chunk::Chunk()
    : blocks_(static_cast<std::size_t>(Width * Height * Depth), 0) {}

std::size_t Chunk::index(int x, int y, int z) {
    if (x < 0 || x >= Width || y < 0 || y >= Height ||
        z < 0 || z >= Depth) {
        throw std::out_of_range("Chunk coordinates outside bounds");
    }
    return static_cast<std::size_t>((y * Depth + z) * Width + x);
}

std::uint8_t Chunk::get(int x, int y, int z) const {
    return blocks_.at(index(x, y, z));
}

void Chunk::set(int x, int y, int z, std::uint8_t type) {
    blocks_.at(index(x, y, z)) = type;
}

void Chunk::generate(int world_x, int world_z) {
    for (int z = 0; z < Depth; ++z) {
        for (int x = 0; x < Width; ++x) {
            const int wx = world_x + x;
            const int wz = world_z + z;
            const int wave = ((wx * 13 + wz * 7) ^ (wx * wz + 19)) & 7;
            const int surface = 7 + wave / 2;

            for (int y = 0; y <= surface && y < Height; ++y) {
                const std::uint8_t type =
                    (y == surface) ? 2 : (y >= surface - 3 ? 1 : 3);
                set(x, y, z, type);
            }
        }
    }
}

} // namespace voxel
