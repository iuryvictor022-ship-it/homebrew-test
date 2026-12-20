#include "x360/cpu_tests.hpp"
#include "x360/ppc_cpu.hpp"

namespace x360 {

bool run_cpu_smoke_tests() {
    PpcCpu cpu;

    // addi r3,r0,42
    if (!cpu.step((14u << 26u) | (3u << 21u) | 42u) ||
        cpu.gpr[3] != 42u || cpu.pc != 4u) return false;

    // addis r4,r0,1 => 0x10000
    if (!cpu.step((15u << 26u) | (4u << 21u) | 1u) ||
        cpu.gpr[4] != 0x10000u) return false;

    // ori r5,r3,0x100
    if (!cpu.step((24u << 26u) | (3u << 21u) | (5u << 16u) | 0x100u) ||
        cpu.gpr[5] != 0x12au) return false;

    // Relative branch from address 12 by +8 bytes.
    if (!cpu.step((18u << 26u) | 8u) || cpu.pc != 20u) return false;

    const std::array<std::uint8_t, 4> bytes{{0x38, 0x60, 0x00, 0x2a}};
    if (PpcCpu::decode_big_endian(bytes) !=
        ((14u << 26u) | (3u << 21u) | 42u)) return false;

    // An unsupported opcode must be rejected without advancing the PC.
    const std::uint64_t before = cpu.pc;
    if (cpu.step(0u) || cpu.pc != before) return false;
    return true;
}

} // namespace x360
