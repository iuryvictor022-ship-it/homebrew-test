#pragma once

#include "voxel/chunk.hpp"

#include <cstdint>
#include <vector>

namespace voxel {

struct Vertex {
    float x;
    float y;
    float z;
    float nx;
    float ny;
    float nz;
    std::uint8_t block_type;
};

struct Mesh {
    std::vector<Vertex> vertices;
};

Mesh build_visible_face_mesh(const Chunk& chunk);

} // namespace voxel
