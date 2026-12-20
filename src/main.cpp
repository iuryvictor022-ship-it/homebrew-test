#include "x360/cpu_tests.hpp"
#include "voxel/chunk.hpp"
#include "voxel/interaction.hpp"
#include "voxel/mesh.hpp"
#include "voxel/player.hpp"
#include "voxel/renderer.hpp"
#include "voxel/world.hpp"

#include <iostream>

int main() {
    if (!x360::run_cpu_smoke_tests() || !x360::run_xex_header_tests()) {
        std::cerr << "Xbox 360 research metadata/CPU smoke tests failed\n";
        return 1;
    }
    voxel::World small_world(16, 8, 16);
    small_world.generate_demo_terrain();

    voxel::Chunk chunk;
    chunk.generate();
    const voxel::Mesh mesh = voxel::build_visible_face_mesh(chunk);

    std::size_t solid_blocks = 0;
    for (int y = 0; y < voxel::Chunk::Height; ++y)
        for (int z = 0; z < voxel::Chunk::Depth; ++z)
            for (int x = 0; x < voxel::Chunk::Width; ++x)
                if (chunk.get(x, y, z) != 0) ++solid_blocks;

    voxel::Player player;
    const voxel::Vec3 view = player.forward();
    const auto hit = voxel::raycast_blocks(chunk, {8.5f, 14.0f, 8.5f},
                                            {0.0f, -1.0f, 0.0f}, 20.0f);
    voxel::Chunk edit_test = chunk;
    const bool removed = hit && voxel::remove_targeted_block(edit_test, *hit);
    const bool placed = hit && voxel::place_block_adjacent(edit_test, *hit, 2);
    player.update({1.0f, 0.0f, 0.0f, 12.0f, -4.0f}, 1.0f / 60.0f);

    voxel::SoftwareRenderer renderer(480, 270);
    renderer.render(mesh, player);
    if (!renderer.save_ppm("voxel-preview.ppm")) {
        std::cerr << "Could not save preview image\n";
        return 1;
    }

    if (solid_blocks == 0 || mesh.vertices.empty() ||
        mesh.vertices.size() % 6 != 0 || !hit || !removed || !placed ||
        view.z < 0.99f || player.position.z <= 8.0f) {
        std::cerr << "Prototype validation failed\n";
        return 1;
    }

    std::cout << "Xbox 360 PowerPC + XEX2 metadata research subset: OK\n";
    std::cout << "Legacy Voxel research core: OK\n"
              << "Chunk: " << voxel::Chunk::Width << "x"
              << voxel::Chunk::Height << "x" << voxel::Chunk::Depth << "\n"
              << "Solid blocks: " << solid_blocks << "\n"
              << "Visible mesh triangles: " << mesh.vertices.size() / 3 << "\n"
              << "Player controller and block raycast: OK\n"
              << "Block removal and placement: OK\n"
              << "Software 3D preview: voxel-preview.ppm (480x270)\n";
    return 0;
}
