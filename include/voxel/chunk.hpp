#pragma once

#include <cstdint>
#include <vector>

namespace voxel {

class Chunk {
public:
    static constexpr int Width = 16;
    static constexpr int Height = 32;
    static constexpr int Depth = 16;

    Chunk();
    std::uint8_t get(int x, int y, int z) const;
    void set(int x, int y, int z, std::uint8_t type);
    void generate(int world_x = 0, int world_z = 0);

private:
    static std::size_t index(int x, int y, int z);
    std::vector<std::uint8_t> blocks_;
};

} // namespace voxel
