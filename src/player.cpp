#include "voxel/player.hpp"

#include <algorithm>
#include <cmath>

namespace voxel {

Vec3 Player::forward() const {
    const float cp = std::cos(pitch);
    return {std::sin(yaw) * cp, std::sin(pitch),
            std::cos(yaw) * cp};
}

void Player::update(const PlayerInput& input, float delta_seconds) {
    const float dt = std::clamp(delta_seconds, 0.0f, 0.1f);
    yaw += input.look_x * look_sensitivity;
    pitch -= input.look_y * look_sensitivity;
    constexpr float limit = 1.55334306f;
    pitch = std::clamp(pitch, -limit, limit);

    const float sy = std::sin(yaw);
    const float cy = std::cos(yaw);
    float dx = sy * input.forward + cy * input.right;
    float dz = cy * input.forward - sy * input.right;
    const float length = std::sqrt(dx * dx + dz * dz);
    if (length > 1.0f) {
        dx /= length;
        dz /= length;
    }
    position.x += dx * move_speed * dt;
    position.y += input.vertical * move_speed * dt;
    position.z += dz * move_speed * dt;
}

std::optional<BlockHit> raycast_blocks(const Chunk& chunk, Vec3 origin,
                                       Vec3 direction, float max_distance) {
    const float magnitude = std::sqrt(direction.x * direction.x +
        direction.y * direction.y + direction.z * direction.z);
    if (magnitude <= 0.000001f || max_distance < 0.0f) return std::nullopt;
    direction.x /= magnitude;
    direction.y /= magnitude;
    direction.z /= magnitude;

    int x = static_cast<int>(std::floor(origin.x));
    int y = static_cast<int>(std::floor(origin.y));
    int z = static_cast<int>(std::floor(origin.z));
    const int step_x = direction.x > 0 ? 1 : (direction.x < 0 ? -1 : 0);
    const int step_y = direction.y > 0 ? 1 : (direction.y < 0 ? -1 : 0);
    const int step_z = direction.z > 0 ? 1 : (direction.z < 0 ? -1 : 0);
    const float inf = 1.0e30f;
    const float delta_x = step_x ? std::abs(1.0f / direction.x) : inf;
    const float delta_y = step_y ? std::abs(1.0f / direction.y) : inf;
    const float delta_z = step_z ? std::abs(1.0f / direction.z) : inf;
    float max_x = step_x > 0 ? (x + 1.0f - origin.x) * delta_x
                             : (step_x < 0 ? (origin.x - x) * delta_x : inf);
    float max_y = step_y > 0 ? (y + 1.0f - origin.y) * delta_y
                             : (step_y < 0 ? (origin.y - y) * delta_y : inf);
    float max_z = step_z > 0 ? (z + 1.0f - origin.z) * delta_z
                             : (step_z < 0 ? (origin.z - z) * delta_z : inf);
    float travelled = 0.0f;
    Vec3 normal{};

    while (travelled <= max_distance) {
        if (x >= 0 && x < Chunk::Width && y >= 0 && y < Chunk::Height &&
            z >= 0 && z < Chunk::Depth && chunk.get(x, y, z) != 0) {
            return BlockHit{x, y, z, travelled, normal};
        }
        if (max_x < max_y && max_x < max_z) {
            x += step_x; travelled = max_x; max_x += delta_x;
            normal = {-static_cast<float>(step_x), 0, 0};
        } else if (max_y < max_z) {
            y += step_y; travelled = max_y; max_y += delta_y;
            normal = {0, -static_cast<float>(step_y), 0};
        } else {
            z += step_z; travelled = max_z; max_z += delta_z;
            normal = {0, 0, -static_cast<float>(step_z)};
        }
    }
    return std::nullopt;
}

} // namespace voxel
