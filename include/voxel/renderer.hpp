#pragma once

#include "voxel/mesh.hpp"
#include "voxel/player.hpp"

#include <string>
#include <vector>

namespace voxel {

struct Color {
    unsigned char r, g, b;
};

class SoftwareRenderer {
public:
    SoftwareRenderer(int width, int height);
    void render(const Mesh& mesh, const Player& camera);
    bool save_ppm(const std::string& path) const;
    int width() const { return width_; }
    int height() const { return height_; }

private:
    int width_;
    int height_;
    std::vector<Color> pixels_;
    std::vector<float> depth_;
};

} // namespace voxel
