#include "voxel/world.hpp"

#include <iostream>

int main() {
    voxel::World world(16, 8, 16);
    world.generate_demo_terrain();

    std::size_t solid_blocks = 0;
    for (int y = 0; y < world.height(); ++y) {
        for (int z = 0; z < world.depth(); ++z) {
            for (int x = 0; x < world.width(); ++x) {
                if (world.at(x, y, z).type != 0) {
                    ++solid_blocks;
                }
            }
        }
    }

    std::cout << "Legacy Voxel research core: OK\n"
              << "Prototype world: " << world.width() << "x"
              << world.height() << "x" << world.depth() << "\n"
              << "Non-empty blocks: " << solid_blocks << "\n";
    return 0;
}
