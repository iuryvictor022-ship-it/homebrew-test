#include "x360/ppc_cpu.hpp"

namespace x360 {
namespace {

std::int64_t sign_extend(std::uint32_t value, unsigned bits) {
    const std::uint32_t sign = 1u << (bits - 1u);
    if ((value & sign) != 0u)
        return static_cast<std::int64_t>(value) - (std::int64_t{1} << bits);
    return static_cast<std::int64_t>(value);
}

} // namespace

bool PpcCpu::step(std::uint32_t instruction) {
    const std::uint32_t opcode = instruction >> 26u;
    const unsigned rd = (instruction >> 21u) & 31u;
    const unsigned ra = (instruction >> 16u) & 31u;
    const std::uint16_t immediate = static_cast<std::uint16_t>(instruction);
    const std::uint64_t base = ra == 0 ? 0 : gpr[ra];
    const std::uint64_t next_pc = pc + 4u;

    switch (opcode) {
    case 14: // addi
        gpr[rd] = base + static_cast<std::uint64_t>(
            static_cast<std::int64_t>(static_cast<std::int16_t>(immediate)));
        pc = next_pc;
        return true;
    case 15: // addis
        gpr[rd] = base + static_cast<std::uint64_t>(
            static_cast<std::int64_t>(static_cast<std::int16_t>(immediate)) * 65536);
        pc = next_pc;
        return true;
    case 24: // ori: RS is encoded in the RT field
        gpr[ra] = gpr[rd] | static_cast<std::uint64_t>(immediate);
        pc = next_pc;
        return true;
    case 25: // oris
        gpr[ra] = gpr[rd] | (static_cast<std::uint64_t>(immediate) << 16u);
        pc = next_pc;
        return true;
    case 26: // xori
        gpr[ra] = gpr[rd] ^ static_cast<std::uint64_t>(immediate);
        pc = next_pc;
        return true;
    case 28: // andi.
        gpr[ra] = gpr[rd] & static_cast<std::uint64_t>(immediate);
        pc = next_pc;
        return true;
    case 18: { // b (unconditional relative/absolute branch)
        const std::uint32_t displacement = instruction & 0x03fffffcu;
        const std::int64_t signed_displacement = sign_extend(displacement, 26);
        const bool absolute = (instruction & 2u) != 0;
        pc = absolute ? static_cast<std::uint64_t>(signed_displacement)
                      : static_cast<std::uint64_t>(
                            static_cast<std::int64_t>(pc) + signed_displacement);
        return true;
    }
    default:
        return false;
    }
}

std::uint32_t PpcCpu::decode_big_endian(
    const std::array<std::uint8_t, 4>& bytes) {
    return (static_cast<std::uint32_t>(bytes[0]) << 24u) |
           (static_cast<std::uint32_t>(bytes[1]) << 16u) |
           (static_cast<std::uint32_t>(bytes[2]) << 8u) |
           static_cast<std::uint32_t>(bytes[3]);
}

} // namespace x360
