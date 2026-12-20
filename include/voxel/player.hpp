#pragma once

#include "voxel/chunk.hpp"

#include <optional>

namespace voxel {

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct PlayerInput {
    float forward = 0.0f;
    float right = 0.0f;
    float vertical = 0.0f;
    float look_x = 0.0f;
    float look_y = 0.0f;
};

struct BlockHit {
    int x = 0;
    int y = 0;
    int z = 0;
    float distance = 0.0f;
    Vec3 normal{};
};

class Player {
public:
    Vec3 position{8.0f, 14.0f, 8.0f};
    float yaw = 0.0f;
    float pitch = 0.0f;
    float move_speed = 5.0f;
    float look_sensitivity = 0.0025f;

    Vec3 forward() const;
    void update(const PlayerInput& input, float delta_seconds);
};

std::optional<BlockHit> raycast_blocks(const Chunk& chunk, Vec3 origin,
                                       Vec3 direction, float max_distance);

} // namespace voxel
