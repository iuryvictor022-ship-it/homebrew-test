#include "x360/ppc_cpu.hpp"

namespace x360 {
namespace {
std::int64_t sign_extend(std::uint32_t value, unsigned bits) {
    const std::uint32_t sign = 1u << (bits - 1u);
    if ((value & sign) != 0u)
        return static_cast<std::int64_t>(value) - (std::int64_t{1} << bits);
    return static_cast<std::int64_t>(value);
}
}

GuestMemory::GuestMemory(std::size_t size) : bytes_(size, 0) {}

bool GuestMemory::read8(std::uint32_t address, std::uint8_t& value) const {
    if (address >= bytes_.size()) return false;
    value = bytes_[address];
    return true;
}

bool GuestMemory::read32(std::uint32_t address, std::uint32_t& value) const {
    if (address > bytes_.size() || bytes_.size() - address < 4u || (address & 3u))
        return false;
    value = (static_cast<std::uint32_t>(bytes_[address]) << 24u) |
            (static_cast<std::uint32_t>(bytes_[address + 1u]) << 16u) |
            (static_cast<std::uint32_t>(bytes_[address + 2u]) << 8u) |
            static_cast<std::uint32_t>(bytes_[address + 3u]);
    return true;
}

bool GuestMemory::write8(std::uint32_t address, std::uint8_t value) {
    if (address >= bytes_.size()) return false;
    bytes_[address] = value;
    return true;
}

bool GuestMemory::write32(std::uint32_t address, std::uint32_t value) {
    if (address > bytes_.size() || bytes_.size() - address < 4u || (address & 3u))
        return false;
    bytes_[address] = static_cast<std::uint8_t>(value >> 24u);
    bytes_[address + 1u] = static_cast<std::uint8_t>(value >> 16u);
    bytes_[address + 2u] = static_cast<std::uint8_t>(value >> 8u);
    bytes_[address + 3u] = static_cast<std::uint8_t>(value);
    return true;
}

bool PpcCpu::step(std::uint32_t instruction) {
    const std::uint32_t opcode = instruction >> 26u;
    const unsigned rt_rs = (instruction >> 21u) & 31u;
    const unsigned ra = (instruction >> 16u) & 31u;
    const std::uint16_t immediate = static_cast<std::uint16_t>(instruction);
    const std::uint64_t base = ra == 0 ? 0 : gpr[ra];
    const std::uint64_t next_pc = pc + 4u;

    if (opcode == 31u) { // selected X-form integer operations, Rc=0 only
        const unsigned rb = (instruction >> 11u) & 31u;
        const unsigned xo = (instruction >> 1u) & 0x3ffu;
        switch (xo) {
        case 40:  gpr[ra] = gpr[rb] - gpr[rt_rs]; pc = next_pc; return true; // subf
        case 266: gpr[ra] = gpr[rt_rs] + gpr[rb]; pc = next_pc; return true; // add
        case 28:  gpr[ra] = gpr[rt_rs] & gpr[rb]; pc = next_pc; return true; // and
        case 444: gpr[ra] = gpr[rt_rs] | gpr[rb]; pc = next_pc; return true; // or
        case 316: gpr[ra] = gpr[rt_rs] ^ gpr[rb]; pc = next_pc; return true; // xor
        default: return false;
        }
    }

    switch (opcode) {
    case 14: // addi
        gpr[rt_rs] = base + static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int16_t>(immediate)));
        pc = next_pc; return true;
    case 15: // addis
        gpr[rt_rs] = base + static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int16_t>(immediate)) * 65536);
        pc = next_pc; return true;
    case 24: // ori
        gpr[ra] = gpr[rt_rs] | immediate; pc = next_pc; return true;
    case 25: // oris
        gpr[ra] = gpr[rt_rs] | (static_cast<std::uint64_t>(immediate) << 16u); pc = next_pc; return true;
    case 26: // xori
        gpr[ra] = gpr[rt_rs] ^ immediate; pc = next_pc; return true;
    case 28: // andi.
        gpr[ra] = gpr[rt_rs] & immediate; pc = next_pc; return true;
    case 32: { // lwz
        std::uint32_t value = 0;
        const std::uint32_t address = static_cast<std::uint32_t>(base + static_cast<std::int16_t>(immediate));
        if (!memory.read32(address, value)) return false;
        gpr[rt_rs] = value; pc = next_pc; return true;
    }
    case 34: { // lbz
        std::uint8_t value = 0;
        const std::uint32_t address = static_cast<std::uint32_t>(base + static_cast<std::int16_t>(immediate));
        if (!memory.read8(address, value)) return false;
        gpr[rt_rs] = value; pc = next_pc; return true;
    }
    case 36: { // stw
        const std::uint32_t address = static_cast<std::uint32_t>(base + static_cast<std::int16_t>(immediate));
        if (!memory.write32(address, static_cast<std::uint32_t>(gpr[rt_rs]))) return false;
        pc = next_pc; return true;
    }
    case 38: { // stb
        const std::uint32_t address = static_cast<std::uint32_t>(base + static_cast<std::int16_t>(immediate));
        if (!memory.write8(address, static_cast<std::uint8_t>(gpr[rt_rs]))) return false;
        pc = next_pc; return true;
    }
    case 18: { // b; LK updates LR
        const std::uint32_t displacement = instruction & 0x03fffffcu;
        const std::int64_t signed_displacement = sign_extend(displacement, 26);
        const bool absolute = (instruction & 2u) != 0;
        if ((instruction & 1u) != 0) lr = next_pc;
        pc = absolute ? static_cast<std::uint64_t>(signed_displacement)
                      : static_cast<std::uint64_t>(static_cast<std::int64_t>(pc) + signed_displacement);
        return true;
    }
    default: return false;
    }
}

std::uint32_t PpcCpu::decode_big_endian(const std::array<std::uint8_t, 4>& b) {
    return (static_cast<std::uint32_t>(b[0]) << 24u) |
           (static_cast<std::uint32_t>(b[1]) << 16u) |
           (static_cast<std::uint32_t>(b[2]) << 8u) | b[3];
}
} // namespace x360
