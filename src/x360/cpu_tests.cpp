#include "x360/cpu_tests.hpp"
#include "x360/ppc_cpu.hpp"

namespace x360 {
bool run_cpu_smoke_tests() {
    PpcCpu cpu;
    if (!cpu.step((14u << 26u) | (3u << 21u) | 42u) || cpu.gpr[3] != 42u || cpu.pc != 4u) return false;
    if (!cpu.step((15u << 26u) | (4u << 21u) | 1u) || cpu.gpr[4] != 0x10000u) return false;
    if (!cpu.step((24u << 26u) | (3u << 21u) | (5u << 16u) | 0x100u) || cpu.gpr[5] != 0x12au) return false;

    // Store and reload a word in bounded, big-endian guest RAM.
    cpu.gpr[6] = 0x12345678u;
    if (!cpu.step((36u << 26u) | (6u << 21u) | 0x100u)) return false; // stw r6,0x100(r0)
    if (!cpu.step((32u << 26u) | (7u << 21u) | 0x100u) || cpu.gpr[7] != 0x12345678u) return false;

    // Byte access and bounds rejection.
    if (!cpu.step((38u << 26u) | (6u << 21u) | 0x104u)) return false; // stb
    if (!cpu.step((34u << 26u) | (8u << 21u) | 0x104u) || cpu.gpr[8] != 0x78u) return false;
    const auto pc_before_fault = cpu.pc;
    if (cpu.step((32u << 26u) | (9u << 21u) | 0xffffu) || cpu.pc != pc_before_fault) return false;

    // Relative branch with link records the return address.
    const std::uint32_t branch_pc = static_cast<std::uint32_t>(cpu.pc);
    if (!cpu.step((18u << 26u) | 9u) || cpu.pc != branch_pc + 8u || cpu.lr != branch_pc + 4u) return false;

    const std::array<std::uint8_t, 4> bytes{{0x38, 0x60, 0x00, 0x2a}};
    if (PpcCpu::decode_big_endian(bytes) != ((14u << 26u) | (3u << 21u) | 42u)) return false;
    const auto before = cpu.pc;
    if (cpu.step(0u) || cpu.pc != before) return false;
    return true;
}
} // namespace x360
