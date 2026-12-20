#include "voxel/mesh.hpp"

namespace voxel {
namespace {

struct Point { float x, y, z; };

void add_face(Mesh& mesh, const Point (&p)[4], float nx, float ny,
              float nz, std::uint8_t type) {
    const int order[6] = {0, 1, 2, 0, 2, 3};
    for (int i : order) {
        const Point& v = p[i];
        mesh.vertices.push_back(
            Vertex{v.x, v.y, v.z, nx, ny, nz, type});
    }
}

} // namespace

Mesh build_visible_face_mesh(const Chunk& chunk) {
    Mesh mesh;
    for (int y = 0; y < Chunk::Height; ++y) {
        for (int z = 0; z < Chunk::Depth; ++z) {
            for (int x = 0; x < Chunk::Width; ++x) {
                const std::uint8_t type = chunk.get(x, y, z);
                if (type == 0) continue;

                if (y == Chunk::Height - 1 || chunk.get(x, y + 1, z) == 0) {
                    const Point p[4] = {{float(x),float(y+1),float(z)},
                        {float(x+1),float(y+1),float(z)},
                        {float(x+1),float(y+1),float(z+1)},
                        {float(x),float(y+1),float(z+1)}};
                    add_face(mesh, p, 0, 1, 0, type);
                }
                if (y == 0 || chunk.get(x, y - 1, z) == 0) {
                    const Point p[4] = {{float(x),float(y),float(z+1)},
                        {float(x+1),float(y),float(z+1)},
                        {float(x+1),float(y),float(z)},
                        {float(x),float(y),float(z)}};
                    add_face(mesh, p, 0, -1, 0, type);
                }
                if (x == 0 || chunk.get(x - 1, y, z) == 0) {
                    const Point p[4] = {{float(x),float(y),float(z)},
                        {float(x),float(y+1),float(z)},
                        {float(x),float(y+1),float(z+1)},
                        {float(x),float(y),float(z+1)}};
                    add_face(mesh, p, -1, 0, 0, type);
                }
                if (x == Chunk::Width - 1 || chunk.get(x + 1, y, z) == 0) {
                    const Point p[4] = {{float(x+1),float(y),float(z+1)},
                        {float(x+1),float(y+1),float(z+1)},
                        {float(x+1),float(y+1),float(z)},
                        {float(x+1),float(y),float(z)}};
                    add_face(mesh, p, 1, 0, 0, type);
                }
                if (z == 0 || chunk.get(x, y, z - 1) == 0) {
                    const Point p[4] = {{float(x+1),float(y),float(z)},
                        {float(x+1),float(y+1),float(z)},
                        {float(x),float(y+1),float(z)},
                        {float(x),float(y),float(z)}};
                    add_face(mesh, p, 0, 0, -1, type);
                }
                if (z == Chunk::Depth - 1 || chunk.get(x, y, z + 1) == 0) {
                    const Point p[4] = {{float(x),float(y),float(z+1)},
                        {float(x),float(y+1),float(z+1)},
                        {float(x+1),float(y+1),float(z+1)},
                        {float(x+1),float(y),float(z+1)}};
                    add_face(mesh, p, 0, 0, 1, type);
                }
            }
        }
    }
    return mesh;
}

} // namespace voxel
