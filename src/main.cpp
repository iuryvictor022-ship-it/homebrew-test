#include "voxel/chunk.hpp"
#include "voxel/mesh.hpp"
#include "voxel/world.hpp"

#include <iostream>

int main() {
    voxel::World small_world(16, 8, 16);
    small_world.generate_demo_terrain();

    voxel::Chunk chunk;
    chunk.generate();
    const voxel::Mesh mesh = voxel::build_visible_face_mesh(chunk);

    std::size_t solid_blocks = 0;
    for (int y = 0; y < voxel::Chunk::Height; ++y) {
        for (int z = 0; z < voxel::Chunk::Depth; ++z) {
            for (int x = 0; x < voxel::Chunk::Width; ++x) {
                if (chunk.get(x, y, z) != 0) ++solid_blocks;
            }
        }
    }

    if (solid_blocks == 0 || mesh.vertices.empty() ||
        mesh.vertices.size() % 6 != 0) {
        std::cerr << "Prototype validation failed\n";
        return 1;
    }

    std::cout << "Legacy Voxel research core: OK\n"
              << "Chunk dimensions: " << voxel::Chunk::Width << "x"
              << voxel::Chunk::Height << "x" << voxel::Chunk::Depth << "\n"
              << "Generated solid blocks: " << solid_blocks << "\n"
              << "Visible mesh triangles: " << mesh.vertices.size() / 3 << "\n";
    return 0;
}
