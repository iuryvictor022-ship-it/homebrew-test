#pragma once

#include <cstdint>
#include <vector>

namespace voxel {

struct Block {
    std::uint8_t type = 0;
};

class World {
public:
    explicit World(int width, int height, int depth);

    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }
    int depth() const noexcept { return depth_; }

    Block& at(int x, int y, int z);
    const Block& at(int x, int y, int z) const;
    void generate_demo_terrain();

private:
    int index(int x, int y, int z) const;
    int width_;
    int height_;
    int depth_;
    std::vector<Block> blocks_;
};

} // namespace voxel
