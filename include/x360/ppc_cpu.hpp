#pragma once

#include <array>
#include <cstdint>

namespace x360 {

// Minimal, clean-room PowerPC instruction interpreter used for research.
// This is not an Xbox 360 CPU implementation or an XEX loader.
class PpcCpu {
public:
    std::array<std::uint64_t, 32> gpr{};
    std::uint64_t pc = 0;

    // Executes one 32-bit PowerPC instruction. Returns false for
    // instructions outside the deliberately small supported subset.
    bool step(std::uint32_t instruction);

    static std::uint32_t decode_big_endian(const std::array<std::uint8_t, 4>& bytes);
};

} // namespace x360
