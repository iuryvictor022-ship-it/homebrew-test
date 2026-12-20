#include "voxel/world.hpp"

#include <stdexcept>

namespace voxel {

World::World(int width, int height, int depth)
    : width_(width), height_(height), depth_(depth),
      blocks_(static_cast<std::size_t>(width) *
              static_cast<std::size_t>(height) *
              static_cast<std::size_t>(depth)) {
    if (width <= 0 || height <= 0 || depth <= 0) {
        throw std::invalid_argument("World dimensions must be positive");
    }
}

int World::index(int x, int y, int z) const {
    if (x < 0 || x >= width_ || y < 0 || y >= height_ ||
        z < 0 || z >= depth_) {
        throw std::out_of_range("Block coordinates outside world");
    }
    return (y * depth_ + z) * width_ + x;
}

Block& World::at(int x, int y, int z) {
    return blocks_.at(static_cast<std::size_t>(index(x, y, z)));
}

const Block& World::at(int x, int y, int z) const {
    return blocks_.at(static_cast<std::size_t>(index(x, y, z)));
}

void World::generate_demo_terrain() {
    for (int z = 0; z < depth_; ++z) {
        for (int x = 0; x < width_; ++x) {
            at(x, 0, z).type = 1; // original prototype block ID: soil
            if (height_ > 1) {
                at(x, 1, z).type = 2; // original prototype block ID: grass
            }
        }
    }
}

} // namespace voxel
