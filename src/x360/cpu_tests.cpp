#include "x360/cpu_tests.hpp"
#include "x360/ppc_cpu.hpp"
#include "x360/xex2_header.hpp"
#include <vector>

namespace x360 {
bool run_cpu_smoke_tests() {
    PpcCpu cpu;
    if (!cpu.step((14u << 26u) | (3u << 21u) | 42u) || cpu.gpr[3] != 42u || cpu.pc != 4u) return false;
    if (!cpu.step((15u << 26u) | (4u << 21u) | 1u) || cpu.gpr[4] != 0x10000u) return false;
    if (!cpu.step((24u << 26u) | (3u << 21u) | (5u << 16u) | 0x100u) || cpu.gpr[5] != 0x12au) return false;
    cpu.gpr[6] = 0x12345678u;
    if (!cpu.step((36u << 26u) | (6u << 21u) | 0x100u)) return false;
    if (!cpu.step((32u << 26u) | (7u << 21u) | 0x100u) || cpu.gpr[7] != 0x12345678u) return false;
    if (!cpu.step((38u << 26u) | (6u << 21u) | 0x104u)) return false;
    if (!cpu.step((34u << 26u) | (8u << 21u) | 0x104u) || cpu.gpr[8] != 0x78u) return false;
    const auto pc_before_fault = cpu.pc;
    if (cpu.step((32u << 26u) | (9u << 21u) | 0xffffu) || cpu.pc != pc_before_fault) return false;
    const std::uint32_t branch_pc = static_cast<std::uint32_t>(cpu.pc);
    if (!cpu.step((18u << 26u) | 9u) || cpu.pc != branch_pc + 8u || cpu.lr != branch_pc + 4u) return false;
    // X-form integer arithmetic and logical instructions.
    cpu.gpr[10] = 19u; cpu.gpr[11] = 7u;
    const auto xform = [](unsigned rt, unsigned ra, unsigned rb, unsigned xo) {
        return (31u << 26u) | (rt << 21u) | (ra << 16u) | (rb << 11u) | (xo << 1u);
    };
    if (!cpu.step(xform(10, 12, 11, 266)) || cpu.gpr[12] != 26u) return false;
    if (!cpu.step(xform(11, 13, 10, 40)) || cpu.gpr[13] != 12u) return false;
    if (!cpu.step(xform(10, 14, 11, 28)) || cpu.gpr[14] != 3u) return false;
    if (!cpu.step(xform(10, 15, 11, 444)) || cpu.gpr[15] != 23u) return false;
    if (!cpu.step(xform(10, 16, 11, 316)) || cpu.gpr[16] != 20u) return false;

    const std::array<std::uint8_t, 4> bytes{{0x38, 0x60, 0x00, 0x2a}};
    if (PpcCpu::decode_big_endian(bytes) != ((14u << 26u) | (3u << 21u) | 42u)) return false;
    const auto before = cpu.pc;
    return !cpu.step(0u) && cpu.pc == before;
}
bool run_xex_header_tests() {
    std::vector<std::uint8_t> bytes(40u, 0u);
    bytes[0]='X'; bytes[1]='E'; bytes[2]='X'; bytes[3]='2';
    // Two optional header records; values are metadata offsets/flags only.
    bytes[7]=0x01; // module flags
    bytes[11]=0x20; // image offset
    bytes[19]=0x30; // security-info offset
    bytes[23]=0x02; // optional header count
    bytes[27]=0xAA; bytes[31]=0xBB;
    Xex2HeaderInfo info;
    if (!inspect_xex2_header(bytes, info) || info.module_flags != 1u ||
        info.image_offset != 0x20u || info.security_info_offset != 0x30u ||
        info.optional_headers.size() != 2u) return false;
    bytes[0]='N';
    return !inspect_xex2_header(bytes, info);
}
}
