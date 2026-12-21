#include "x360/cpu_tests.hpp"
#include "x360/ppc_cpu.hpp"
#include "x360/xex2_header.hpp"
#include <vector>
#include <cstdio>
#include <type_traits>

#define X360_TEST_FAIL() do { std::fprintf(stderr, "X360 regression failure at line %d\\n", __LINE__); return false; } while (false)

namespace x360 {
static_assert(!std::is_copy_constructible<PpcCpu>::value, "PpcCpu must not copy its self-referential bus");
static_assert(!std::is_copy_assignable<PpcCpu>::value, "PpcCpu must not copy-assign its self-referential bus");
static_assert(!std::is_move_constructible<PpcCpu>::value, "PpcCpu must not move its self-referential bus");
static_assert(!std::is_move_assignable<PpcCpu>::value, "PpcCpu must not move-assign its self-referential bus");
bool run_cpu_smoke_tests() {
    // Empty and undersized guest RAM must fail safely without changing outputs.
    GuestMemory empty_memory(0u);
    std::uint8_t empty_byte = 0x5au;
    std::uint16_t empty_half = 0x1234u;
    std::uint32_t empty_word = 0x12345678u;
    std::uint64_t empty_double = 0x123456789abcdef0ull;
    if (empty_memory.read8_checked(0u, empty_byte) != MemoryAccessResult::OutOfBounds ||
        empty_byte != 0x5au ||
        empty_memory.write8_checked(0u, 0xa5u) != MemoryAccessResult::OutOfBounds)
        X360_TEST_FAIL();
    if (empty_memory.read16_checked(0u, empty_half) != MemoryAccessResult::OutOfBounds ||
        empty_half != 0x1234u ||
        empty_memory.write16_checked(0u, 0xabcd) != MemoryAccessResult::OutOfBounds)
        X360_TEST_FAIL();
    if (empty_memory.read32_checked(0u, empty_word) != MemoryAccessResult::OutOfBounds ||
        empty_word != 0x12345678u ||
        empty_memory.write32_checked(0u, 0xabcdef01u) != MemoryAccessResult::OutOfBounds)
        X360_TEST_FAIL();
    if (empty_memory.read64_checked(0u, empty_double) != MemoryAccessResult::OutOfBounds ||
        empty_double != 0x123456789abcdef0ull ||
        empty_memory.write64_checked(0u, 0xabcdef0123456789ull) != MemoryAccessResult::OutOfBounds)
        X360_TEST_FAIL();
    GuestMemory short_memory(7u);
    if (short_memory.write64_checked(0u, 0xabcdef0123456789ull) != MemoryAccessResult::OutOfBounds ||
        short_memory.write32_checked(4u, 0x12345678u) != MemoryAccessResult::OutOfBounds ||
        short_memory.write16_checked(6u, 0xabcd) != MemoryAccessResult::OutOfBounds)
        X360_TEST_FAIL();

    // GuestBus translates a mapped RAM window and rejects unmapped addresses.
    GuestMemory mapped_ram(16u);
    GuestBus mapped_bus(mapped_ram, 0x1000u);
    std::uint32_t mapped_word = 0u;
    if (mapped_bus.write32(0x1004u, 0x89abcdefu) != MemoryAccessResult::Success ||
        mapped_bus.read32(0x1004u, mapped_word) != MemoryAccessResult::Success ||
        mapped_word != 0x89abcdefu ||
        mapped_bus.read32(0x0ffcu, mapped_word) != MemoryAccessResult::OutOfBounds ||
        mapped_bus.write8(0x1010u, 0xffu) != MemoryAccessResult::OutOfBounds ||
        mapped_bus.read32(0x100eu, mapped_word) != MemoryAccessResult::Misaligned)
        X360_TEST_FAIL();

    std::uint8_t mapped_byte = 0u;
    std::uint16_t mapped_half = 0u;
    std::uint64_t mapped_double = 0u;
    if (mapped_bus.write8(0x1001u, 0x5au) != MemoryAccessResult::Success ||
        mapped_bus.read8(0x1001u, mapped_byte) != MemoryAccessResult::Success ||
        mapped_byte != 0x5au ||
        mapped_bus.write16(0x1002u, 0x1234u) != MemoryAccessResult::Success ||
        mapped_bus.read16(0x1002u, mapped_half) != MemoryAccessResult::Success ||
        mapped_half != 0x1234u ||
        mapped_bus.write64(0x1008u, 0x0123456789abcdefull) != MemoryAccessResult::Success ||
        mapped_bus.read64(0x1008u, mapped_double) != MemoryAccessResult::Success ||
        mapped_double != 0x0123456789abcdefull ||
        mapped_bus.read16(0x1001u, mapped_half) != MemoryAccessResult::Misaligned ||
        mapped_bus.read64(0x1004u, mapped_double) != MemoryAccessResult::Misaligned)
        X360_TEST_FAIL();

    // A multi-byte access may not wrap beyond the 32-bit guest address space.
    GuestMemory top_ram(8u);
    GuestBus top_bus(top_ram, 0xfffffffcu);
    std::uint32_t top_word = 0u;
    std::uint64_t top_double = 0u;
    if (top_bus.write32(0xfffffffcu, 0x12345678u) != MemoryAccessResult::Success ||
        top_bus.read32(0xfffffffcu, top_word) != MemoryAccessResult::Success ||
        top_word != 0x12345678u ||
        top_bus.read64(0xfffffffcu, top_double) != MemoryAccessResult::OutOfBounds ||
        top_bus.write64(0xfffffffcu, 0x0123456789abcdefull) != MemoryAccessResult::OutOfBounds ||
        top_bus.read8(0xffffffffu, mapped_byte) != MemoryAccessResult::Success ||
        top_bus.read16(0xffffffffu, mapped_half) != MemoryAccessResult::OutOfBounds)
        X360_TEST_FAIL();

    // Non-power-of-two RAM sizes exercise exact-end bounds and alignment.
    GuestMemory edge_memory(9u);
    std::uint64_t edge_value = 0xfeedfacecafebeefull;
    if (edge_memory.write64_checked(0u, 0x0123456789abcdefull) != MemoryAccessResult::Success ||
        edge_memory.read64_checked(0u, edge_value) != MemoryAccessResult::Success ||
        edge_value != 0x0123456789abcdefull) X360_TEST_FAIL();
    std::uint8_t edge_byte = 0u;
    if (edge_memory.read8_checked(0u, edge_byte) != MemoryAccessResult::Success ||
        edge_byte != 0x01u ||
        edge_memory.read8_checked(7u, edge_byte) != MemoryAccessResult::Success ||
        edge_byte != 0xefu) X360_TEST_FAIL();
    edge_value = 0xfeedfacecafebeefull;
    if (edge_memory.read64_checked(1u, edge_value) != MemoryAccessResult::Misaligned ||
        edge_value != 0xfeedfacecafebeefull ||
        edge_memory.read64_checked(8u, edge_value) != MemoryAccessResult::OutOfBounds ||
        edge_value != 0xfeedfacecafebeefull ||
        edge_memory.write64_checked(8u, 0x1122334455667788ull) != MemoryAccessResult::OutOfBounds)
        X360_TEST_FAIL();
    // Sweep small RAM sizes to verify every aligned access boundary.
    for (std::size_t ram_size = 0u; ram_size <= 33u; ++ram_size) {
        GuestMemory swept_memory(ram_size);
        for (std::size_t address = 0u; address <= ram_size + 1u; ++address) {
            std::uint16_t half = 0xaaaau;
            const auto half_result = swept_memory.read16_checked(
                static_cast<std::uint32_t>(address), half);
            const bool half_aligned = (address & 1u) == 0u;
            const bool half_in_range = address <= ram_size && ram_size - address >= 2u;
            const auto half_expected = !half_aligned ? MemoryAccessResult::Misaligned :
                (half_in_range ? MemoryAccessResult::Success : MemoryAccessResult::OutOfBounds);
            if (half_result != half_expected) X360_TEST_FAIL();

            std::uint32_t word = 0xaaaaaaaau;
            const auto word_result = swept_memory.write32_checked(
                static_cast<std::uint32_t>(address), 0x12345678u);
            const bool word_aligned = (address & 3u) == 0u;
            const bool word_in_range = address <= ram_size && ram_size - address >= 4u;
            const auto word_expected = !word_aligned ? MemoryAccessResult::Misaligned :
                (word_in_range ? MemoryAccessResult::Success : MemoryAccessResult::OutOfBounds);
            if (word_result != word_expected) X360_TEST_FAIL();
            if (word_result == MemoryAccessResult::Success &&
                swept_memory.read32_checked(static_cast<std::uint32_t>(address), word) !=
                    MemoryAccessResult::Success)
                X360_TEST_FAIL();
            if (word_result == MemoryAccessResult::Success && word != 0x12345678u)
                X360_TEST_FAIL();
        }
    }

    // Execute a tiny program fetched from guest RAM, then stop on its invalid word.
    PpcCpu program_cpu;
    program_cpu.memory = GuestMemory(12u);
    const std::uint32_t addi_r1_5 = (14u << 26u) | (1u << 21u) | 5u;
    const std::uint32_t addi_r2_r1_3 = (14u << 26u) | (2u << 21u) |
                                       (1u << 16u) | 3u;
    if (program_cpu.memory.write32_checked(0u, addi_r1_5) != MemoryAccessResult::Success ||
        program_cpu.memory.write32_checked(4u, addi_r2_r1_3) != MemoryAccessResult::Success ||
        program_cpu.memory.write32_checked(8u, 0u) != MemoryAccessResult::Success)
        X360_TEST_FAIL();
    std::size_t program_steps = 99u;
    if (program_cpu.run_steps(0u, program_steps) != StepResult::Executed ||
        program_steps != 0u || program_cpu.pc != 0u) X360_TEST_FAIL();
    if (program_cpu.run_steps(4u, program_steps) != StepResult::InvalidInstruction ||
        program_steps != 2u || program_cpu.pc != 8u ||
        program_cpu.gpr[1] != 5u || program_cpu.gpr[2] != 8u)
        X360_TEST_FAIL();

    // Fetch faults must preserve the PC and report zero completed instructions.
    program_cpu.pc = 12u;
    program_steps = 99u;
    if (program_cpu.run_steps(1u, program_steps) != StepResult::MemoryOutOfBounds ||
        program_steps != 0u || program_cpu.pc != 12u)
        X360_TEST_FAIL();

    PpcCpu cpu;
    // Detailed step results keep invalid instructions separate from memory faults.
    if (cpu.step_detailed(0u) != StepResult::InvalidInstruction) X360_TEST_FAIL();
    cpu.gpr[2] = 0x00100000u;
    const std::uint32_t bad_lwz = (32u << 26u) | (1u << 21u) | (2u << 16u);
    if (cpu.step_detailed(bad_lwz) != StepResult::MemoryOutOfBounds) X360_TEST_FAIL();
    // A 64-bit effective address must not wrap into the 32-bit guest RAM window.
    cpu.gpr[2] = 0x100000000ull;
    cpu.gpr[1] = 0xfeedfaceu;
    const auto high_address_pc = cpu.pc;
    if (cpu.step_detailed(bad_lwz) != StepResult::MemoryOutOfBounds ||
        cpu.gpr[1] != 0xfeedfaceu || cpu.pc != high_address_pc) X360_TEST_FAIL();
    const std::uint32_t high_address_stw = (36u << 26u) | (3u << 21u) | (2u << 16u);
    if (cpu.step_detailed(high_address_stw) != StepResult::MemoryOutOfBounds ||
        cpu.pc != high_address_pc) X360_TEST_FAIL();
    // Effective-address addition itself must not wrap at the 64-bit boundary.
    cpu.gpr[2] = 0xffffffffffffffffull;
    const std::uint32_t wrapping_lwz = bad_lwz | 1u;
    if (cpu.step_detailed(wrapping_lwz) != StepResult::MemoryOutOfBounds ||
        cpu.gpr[1] != 0xfeedfaceu || cpu.pc != high_address_pc) X360_TEST_FAIL();
    cpu.gpr[2] = 0u;
    const std::uint32_t misaligned_lwz = (32u << 26u) | (1u << 21u) | (2u << 16u) | 1u;
    if (cpu.step_detailed(misaligned_lwz) != StepResult::MemoryMisaligned) X360_TEST_FAIL();
    // Failed loads must not alter destination registers or advance the guest PC.
    cpu.gpr[2] = 0x00100000u;
    cpu.gpr[1] = 0xfeedfaceu;
    const auto fault_pc = cpu.pc;
    if (cpu.step_detailed(bad_lwz) != StepResult::MemoryOutOfBounds ||
        cpu.gpr[1] != 0xfeedfaceu || cpu.pc != fault_pc) X360_TEST_FAIL();
    // Failed stores must not advance PC or modify any in-range memory bytes.
    cpu.gpr[2] = 0x00100000u;
    cpu.gpr[3] = 0x12345678u;
    std::uint32_t before_store = 0;
    if (cpu.memory.read32_checked(0x100u, before_store) != MemoryAccessResult::Success) X360_TEST_FAIL();
    const std::uint32_t bad_stw = (36u << 26u) | (3u << 21u) | (2u << 16u);
    if (cpu.step_detailed(bad_stw) != StepResult::MemoryOutOfBounds || cpu.pc != fault_pc) X360_TEST_FAIL();
    std::uint32_t after_store = 0;
    if (cpu.memory.read32_checked(0x100u, after_store) != MemoryAccessResult::Success ||
        after_store != before_store) X360_TEST_FAIL();
    // Byte accesses have checked range reporting and no alignment restriction.
    std::uint8_t checked_byte = 0u;
    if (cpu.memory.write8_checked(0x103u, 0x5au) != MemoryAccessResult::Success ||
        cpu.memory.read8_checked(0x103u, checked_byte) != MemoryAccessResult::Success ||
        checked_byte != 0x5au) X360_TEST_FAIL();
    if (cpu.memory.read8_checked(0x00100000u, checked_byte) != MemoryAccessResult::OutOfBounds ||
        cpu.memory.write8_checked(0x00100000u, 0xa5u) != MemoryAccessResult::OutOfBounds)
        X360_TEST_FAIL();
    // lbz/stb permit unaligned byte addresses and preserve state on range faults.
    cpu.gpr[2] = 0x103u;
    cpu.gpr[1] = 0xfeedfaceu;
    const auto byte_load_pc = cpu.pc;
    const std::uint32_t test_lbz = (34u << 26u) | (1u << 21u) | (2u << 16u);
    if (cpu.step_detailed(test_lbz) != StepResult::Executed ||
        cpu.gpr[1] != 0x5au || cpu.pc != byte_load_pc + 4u) X360_TEST_FAIL();
    cpu.gpr[3] = 0x1a5u;
    const std::uint32_t test_stb = (38u << 26u) | (3u << 21u) | (2u << 16u) | 1u;
    if (cpu.step_detailed(test_stb) != StepResult::Executed) X360_TEST_FAIL();
    if (cpu.memory.read8_checked(0x104u, checked_byte) != MemoryAccessResult::Success ||
        checked_byte != 0xa5u) X360_TEST_FAIL();
    cpu.gpr[2] = 0x00100000u;
    cpu.gpr[1] = 0x1122334455667788ull;
    const auto byte_fault_pc = cpu.pc;
    if (cpu.step_detailed(test_lbz) != StepResult::MemoryOutOfBounds ||
        cpu.gpr[1] != 0x1122334455667788ull || cpu.pc != byte_fault_pc) X360_TEST_FAIL();
    if (cpu.step_detailed(test_stb) != StepResult::MemoryOutOfBounds ||
        cpu.pc != byte_fault_pc) X360_TEST_FAIL();
    // Checked memory APIs distinguish alignment faults from range faults.
    std::uint32_t checked_word = 0;
    if (cpu.memory.read32_checked(1u, checked_word) != MemoryAccessResult::Misaligned) X360_TEST_FAIL();
    if (cpu.memory.read32_checked(0x00100000u, checked_word) != MemoryAccessResult::OutOfBounds) X360_TEST_FAIL();
    if (cpu.memory.write32_checked(1u, 0x12345678u) != MemoryAccessResult::Misaligned) X360_TEST_FAIL();
    if (cpu.memory.write32_checked(0x00100000u, 0x12345678u) != MemoryAccessResult::OutOfBounds) X360_TEST_FAIL();
    if (cpu.memory.write32_checked(0x100u, 0x12345678u) != MemoryAccessResult::Success) X360_TEST_FAIL();
    if (cpu.memory.read32_checked(0x100u, checked_word) != MemoryAccessResult::Success ||
        checked_word != 0x12345678u) X360_TEST_FAIL();
    std::uint16_t checked_halfword = 0;
    if (cpu.memory.write16_checked(0x102u, 0xabcd) != MemoryAccessResult::Success) X360_TEST_FAIL();
    if (cpu.memory.read16_checked(0x102u, checked_halfword) != MemoryAccessResult::Success ||
        checked_halfword != 0xabcdu) X360_TEST_FAIL();
    if (cpu.memory.read16_checked(0x101u, checked_halfword) != MemoryAccessResult::Misaligned) X360_TEST_FAIL();
    if (cpu.memory.read16_checked(0x00100000u, checked_halfword) != MemoryAccessResult::OutOfBounds) X360_TEST_FAIL();
    if (cpu.memory.write16_checked(0x101u, 0x1234u) != MemoryAccessResult::Misaligned) X360_TEST_FAIL();
    if (cpu.memory.write16_checked(0x00100000u, 0x1234u) != MemoryAccessResult::OutOfBounds) X360_TEST_FAIL();
    // Start the arithmetic instruction sequence from a known reset PC.
    cpu.pc = 0u;
    if (!cpu.step((14u << 26u) | (3u << 21u) | 42u) || cpu.gpr[3] != 42u || cpu.pc != 4u) X360_TEST_FAIL();
    if (!cpu.step((15u << 26u) | (4u << 21u) | 1u) || cpu.gpr[4] != 0x10000u) X360_TEST_FAIL();
    // mulli sign-extends its immediate and reads GPR0 as an ordinary source.
    cpu.gpr[2] = 0x3000u;
    cpu.cr = 0x89abcdefu; cpu.xer = 0x60000000u;
    if (!cpu.step((7u << 26u) | (5u << 21u) | (2u << 16u) | 10u) ||
        cpu.gpr[5] != 0x1e000u || cpu.cr != 0x89abcdefu ||
        cpu.xer != 0x60000000u) X360_TEST_FAIL();
    cpu.gpr[2] = 0x100000001ull;
    if (!cpu.step((7u << 26u) | (6u << 21u) | (2u << 16u) |
                  static_cast<std::uint16_t>(-2)) ||
        cpu.gpr[6] != 0xfffffffdfffffffeull) X360_TEST_FAIL();
    cpu.gpr[0] = 7u;
    if (!cpu.step((7u << 26u) | (7u << 21u) |
                  static_cast<std::uint16_t>(-3)) ||
        cpu.gpr[7] != 0xffffffffffffffebull) X360_TEST_FAIL();
    // subfic subtracts RA from sign-extended SI and sets CA on no borrow.
    cpu.gpr[8] = 5u; cpu.xer = 0x80000000u; cpu.cr = 0x12345678u;
    if (!cpu.step((8u << 26u) | (9u << 21u) | (8u << 16u) | 10u) ||
        cpu.gpr[9] != 5u || (cpu.xer & 0xa0000000u) != 0xa0000000u ||
        cpu.cr != 0x12345678u) X360_TEST_FAIL();
    cpu.gpr[8] = 10u; cpu.xer = 0u;
    if (!cpu.step((8u << 26u) | (9u << 21u) | (8u << 16u) | 5u) ||
        cpu.gpr[9] != 0xfffffffffffffffbull ||
        (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();
    // addic adds sign-extended SI and records unsigned carry-out without touching CR.
    cpu.gpr[8] = 5u; cpu.xer = 0x80000000u; cpu.cr = 0x76543210u;
    if (!cpu.step((12u << 26u) | (9u << 21u) | (8u << 16u) | 10u) ||
        cpu.gpr[9] != 15u || (cpu.xer & 0xa0000000u) != 0x80000000u ||
        cpu.cr != 0x76543210u) X360_TEST_FAIL();
    cpu.gpr[8] = 0xffffffffffffffffull; cpu.xer = 0u;
    if (!cpu.step((12u << 26u) | (9u << 21u) | (8u << 16u) | 1u) ||
        cpu.gpr[9] != 0u || (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    // addic. also records CR0 and includes the sticky XER[SO] bit.
    cpu.gpr[8] = 0u; cpu.xer = 0x80000000u; cpu.cr = 0x76543210u;
    if (!cpu.step((13u << 26u) | (9u << 21u) | (8u << 16u) | 0xffffu) ||
        cpu.gpr[9] != 0xffffffffffffffffull ||
        (cpu.xer & 0xa0000000u) != 0x80000000u ||
        ((cpu.cr >> 28u) & 0xfu) != 9u) X360_TEST_FAIL();
    cpu.gpr[8] = 0xffffffffffffffffull; cpu.xer = 0u;
    if (!cpu.step((13u << 26u) | (9u << 21u) | (8u << 16u) | 1u) ||
        cpu.gpr[9] != 0u || (cpu.xer & 0x20000000u) == 0u ||
        ((cpu.cr >> 28u) & 0xfu) != 2u) X360_TEST_FAIL();
    // mulld stores the low 64 bits of a doubleword product; Rc updates CR0.
    const auto mulld = [](unsigned rt, unsigned ra, unsigned rb, bool record = false) {
        return (31u << 26u) | (rt << 21u) | (ra << 16u) |
               (rb << 11u) | (233u << 1u) | (record ? 1u : 0u);
    };
    cpu.gpr[9] = 0x0000000100000001ull; cpu.gpr[10] = 3u;
    cpu.cr = 0x89abcdefu; cpu.xer = 0x80000000u;
    if (!cpu.step(mulld(11, 9, 10)) || cpu.gpr[11] != 0x0000000300000003ull ||
        cpu.cr != 0x89abcdefu || cpu.xer != 0x80000000u) X360_TEST_FAIL();
    cpu.gpr[9] = 0xffffffffffffffffull; cpu.gpr[10] = 2u;
    if (!cpu.step(mulld(12, 9, 10)) || cpu.gpr[12] != 0xfffffffffffffffeull) X360_TEST_FAIL();
    cpu.gpr[9] = 0x8000000000000000ull; cpu.gpr[10] = 2u;
    if (!cpu.step(mulld(13, 9, 10, true)) || cpu.gpr[13] != 0u ||
        ((cpu.cr >> 28u) & 0xfu) != 3u) X360_TEST_FAIL(); // EQ with sticky SO
    const auto mulld_pc = cpu.pc;
    if (cpu.step(mulld(14, 9, 10) | (1u << 10u)) || cpu.pc != mulld_pc) X360_TEST_FAIL(); // OE form is reserved here

    // mullw keeps the low 32 product bits and sign-extends the word result to 64 bits.
    const auto mullw = [](unsigned rt, unsigned ra, unsigned rb, bool record = false) {
        return (31u << 26u) | (rt << 21u) | (ra << 16u) |
               (rb << 11u) | (235u << 1u) | (record ? 1u : 0u);
    };
    cpu.gpr[9] = 0x0000000100000003ull; cpu.gpr[10] = 7u;
    cpu.cr = 0x76543210u; cpu.xer = 0x80000000u;
    if (!cpu.step(mullw(11, 9, 10)) || cpu.gpr[11] != 21u ||
        cpu.cr != 0x76543210u || cpu.xer != 0x80000000u) X360_TEST_FAIL();
    cpu.gpr[9] = 0xffffffffu; cpu.gpr[10] = 2u;
    if (!cpu.step(mullw(12, 9, 10)) ||
        cpu.gpr[12] != 0xfffffffffffffffeull) X360_TEST_FAIL();
    cpu.gpr[9] = 0x7fffffffu; cpu.gpr[10] = 2u;
    if (!cpu.step(mullw(13, 9, 10, true)) ||
        cpu.gpr[13] != 0xfffffffffffffffeull ||
        ((cpu.cr >> 28u) & 0xfu) != 9u) X360_TEST_FAIL();
    // OE sets OV for signed 32-bit overflow and makes SO sticky.
    cpu.gpr[9] = 0x7fffffffu; cpu.gpr[10] = 2u; cpu.xer = 0u;
    if (!cpu.step(mullw(14, 9, 10) | (1u << 10u)) ||
        cpu.gpr[14] != 0xfffffffffffffffeull ||
        (cpu.xer & 0xc0000000u) != 0xc0000000u) X360_TEST_FAIL();
    cpu.gpr[9] = 3u; cpu.gpr[10] = 7u; cpu.xer = 0xc0000000u;
    if (!cpu.step(mullw(15, 9, 10) | (1u << 10u)) ||
        cpu.gpr[15] != 21u || (cpu.xer & 0xc0000000u) != 0x80000000u) X360_TEST_FAIL();
    cpu.gpr[9] = 0x7fffffffu; cpu.gpr[10] = 2u; cpu.xer = 0u;
    if (!cpu.step(mullw(16, 9, 10, true) | (1u << 10u)) ||
        ((cpu.cr >> 28u) & 0xfu) != 9u) X360_TEST_FAIL();

    // mulhw returns the high word of a signed 32x32 product.
    const auto mulhw = [](unsigned rt, unsigned ra, unsigned rb, bool record = false) {
        return (31u << 26u) | (rt << 21u) | (ra << 16u) |
               (rb << 11u) | (75u << 1u) | (record ? 1u : 0u);
    };
    cpu.gpr[9] = 0x7fffffffu; cpu.gpr[10] = 0x7fffffffu;
    cpu.cr = 0x12345678u; cpu.xer = 0x80000000u;
    if (!cpu.step(mulhw(11, 9, 10)) || cpu.gpr[11] != 0x000000003fffffffull ||
        cpu.cr != 0x12345678u || cpu.xer != 0x80000000u) X360_TEST_FAIL();
    cpu.gpr[9] = 0xfffffffeu; cpu.gpr[10] = 3u;
    if (!cpu.step(mulhw(12, 9, 10)) || cpu.gpr[12] != 0xffffffffffffffffull) X360_TEST_FAIL();
    cpu.gpr[9] = 0x80000000u; cpu.gpr[10] = 0x80000000u;
    if (!cpu.step(mulhw(13, 9, 10, true)) ||
        cpu.gpr[13] != 0x0000000040000000ull ||
        ((cpu.cr >> 28u) & 0xfu) != 5u) X360_TEST_FAIL();
    const auto mulhw_pc = cpu.pc;
    if (cpu.step(mulhw(14, 9, 10) | (1u << 10u)) || cpu.pc != mulhw_pc) X360_TEST_FAIL();

    // mulhwu returns the high word of an unsigned 32x32 product.
    const auto mulhwu = [](unsigned rt, unsigned ra, unsigned rb, bool record = false) {
        return (31u << 26u) | (rt << 21u) | (ra << 16u) |
               (rb << 11u) | (11u << 1u) | (record ? 1u : 0u);
    };
    cpu.gpr[9] = 0xffffffffu; cpu.gpr[10] = 0xffffffffu;
    cpu.cr = 0x87654321u; cpu.xer = 0x80000000u;
    if (!cpu.step(mulhwu(11, 9, 10)) || cpu.gpr[11] != 0xfffffffeu ||
        cpu.cr != 0x87654321u || cpu.xer != 0x80000000u) X360_TEST_FAIL();
    cpu.gpr[9] = 0x80000000u; cpu.gpr[10] = 2u;
    if (!cpu.step(mulhwu(12, 9, 10)) || cpu.gpr[12] != 1u) X360_TEST_FAIL();
    cpu.gpr[9] = 0xffffffffu; cpu.gpr[10] = 0xffffffffu;
    if (!cpu.step(mulhwu(13, 9, 10, true)) ||
        cpu.gpr[13] != 0xfffffffeu ||
        ((cpu.cr >> 28u) & 0xfu) != 9u) X360_TEST_FAIL(); // signed CR0 interpretation of word result
    const auto mulhwu_pc = cpu.pc;
    if (cpu.step(mulhwu(14, 9, 10) | (1u << 10u)) || cpu.pc != mulhwu_pc) X360_TEST_FAIL();

    // mulhd returns the high 64 bits of a signed 128-bit product.
    const auto mulhd = [](unsigned rt, unsigned ra, unsigned rb, bool record = false) {
        return (31u << 26u) | (rt << 21u) | (ra << 16u) |
               (rb << 11u) | (73u << 1u) | (record ? 1u : 0u);
    };
    cpu.gpr[9] = 0x4000000000000000ull; cpu.gpr[10] = 4u;
    cpu.cr = 0x12345678u; cpu.xer = 0x80000000u;
    if (!cpu.step(mulhd(11, 9, 10)) || cpu.gpr[11] != 1u ||
        cpu.cr != 0x12345678u || cpu.xer != 0x80000000u) X360_TEST_FAIL();
    cpu.gpr[9] = 0xffffffffffffffffull; cpu.gpr[10] = 2u;
    if (!cpu.step(mulhd(12, 9, 10)) || cpu.gpr[12] != 0xffffffffffffffffull) X360_TEST_FAIL();
    cpu.gpr[9] = 0x8000000000000000ull; cpu.gpr[10] = 0x8000000000000000ull;
    if (!cpu.step(mulhd(13, 9, 10, true)) || cpu.gpr[13] != 0x4000000000000000ull ||
        ((cpu.cr >> 28u) & 0xfu) != 5u) X360_TEST_FAIL();
    const auto mulhd_pc = cpu.pc;
    if (cpu.step(mulhd(14, 9, 10) | (1u << 10u)) || cpu.pc != mulhd_pc) X360_TEST_FAIL(); // reserved OE bit
    cpu.gpr[2] = 0x123456789abcdef0ull;
    if (!cpu.step((7u << 26u) | (8u << 21u) | (2u << 16u)) ||
        cpu.gpr[8] != 0u) X360_TEST_FAIL();
    if (!cpu.step((24u << 26u) | (3u << 21u) | (5u << 16u) | 0x100u) || cpu.gpr[5] != 0x12au) X360_TEST_FAIL();
    cpu.gpr[6] = 0x12345678u;
    if (!cpu.step((36u << 26u) | (6u << 21u) | 0x100u)) X360_TEST_FAIL();
    if (!cpu.step((32u << 26u) | (7u << 21u) | 0x100u) || cpu.gpr[7] != 0x12345678u) X360_TEST_FAIL();
    if (!cpu.step((38u << 26u) | (6u << 21u) | 0x104u)) X360_TEST_FAIL();
    if (!cpu.step((34u << 26u) | (8u << 21u) | 0x104u) || cpu.gpr[8] != 0x78u) X360_TEST_FAIL();
    // Update-form word operations update RA only after successful memory access.
    cpu.gpr[22] = 0x180u; cpu.gpr[23] = 0xabcdef01u;
    const std::uint32_t stwu = (37u << 26u) | (23u << 21u) | (22u << 16u) | 0x20u;
    if (!cpu.step(stwu) || cpu.gpr[22] != 0x1a0u) X360_TEST_FAIL();
    cpu.gpr[22] = 0x180u;
    const std::uint32_t lwzu = (33u << 26u) | (24u << 21u) | (22u << 16u) | 0x20u;
    if (!cpu.step(lwzu) || cpu.gpr[24] != 0xabcdef01u || cpu.gpr[22] != 0x1a0u) X360_TEST_FAIL();
    const auto update_fault_pc = cpu.pc;
    cpu.gpr[22] = 0x00100000u;
    if (cpu.step(lwzu) || cpu.pc != update_fault_pc || cpu.gpr[22] != 0x00100000u) X360_TEST_FAIL();
    const std::uint32_t invalid_lwzu = (33u << 26u) | (22u << 21u) | (22u << 16u);
    if (cpu.step(invalid_lwzu) || cpu.pc != update_fault_pc) X360_TEST_FAIL();
    // Update-form loads/stores reject RA=0 before touching guest state.
    cpu.gpr[0] = 0xfeedfacecafebeefull;
    cpu.gpr[25] = 0x1122334455667788ull;
    const std::uint32_t invalid_lwzu_zero_ra =
        (33u << 26u) | (25u << 21u) | 0u | 0x20u;
    if (cpu.step_detailed(invalid_lwzu_zero_ra) != StepResult::InvalidForm ||
        cpu.pc != update_fault_pc || cpu.gpr[0] != 0xfeedfacecafebeefull ||
        cpu.gpr[25] != 0x1122334455667788ull) X360_TEST_FAIL();
    const std::uint32_t invalid_stwu_zero_ra =
        (37u << 26u) | (23u << 21u) | 0u | 0x20u;
    if (cpu.step_detailed(invalid_stwu_zero_ra) != StepResult::InvalidForm ||
        cpu.pc != update_fault_pc || cpu.gpr[0] != 0xfeedfacecafebeefull) X360_TEST_FAIL();
    const std::uint32_t invalid_lwzu_same_register =
        (33u << 26u) | (22u << 21u) | (22u << 16u);
    if (cpu.step_detailed(invalid_lwzu_same_register) != StepResult::InvalidForm ||
        cpu.pc != update_fault_pc || cpu.gpr[22] != 0x00100000u) X360_TEST_FAIL();
    const std::uint32_t failing_stwu = (37u << 26u) | (23u << 21u) | (22u << 16u) | 0x20u;
    if (cpu.step_detailed(failing_stwu) != StepResult::MemoryOutOfBounds ||
        cpu.pc != update_fault_pc || cpu.gpr[22] != 0x00100000u) X360_TEST_FAIL();
    cpu.gpr[22] = 0x180u;
    // DS-form 64-bit loads/stores preserve big-endian order and update-form atomicity.
    const auto ld = [](unsigned rt, unsigned ra, std::uint16_t ds, unsigned xo = 0u) {
        return (58u << 26u) | (rt << 21u) | (ra << 16u) |
               (static_cast<std::uint32_t>(ds & 0xfffcu)) | xo;
    };
    const auto std_ = [](unsigned rs, unsigned ra, std::uint16_t ds, unsigned xo = 0u) {
        return (62u << 26u) | (rs << 21u) | (ra << 16u) |
               (static_cast<std::uint32_t>(ds & 0xfffcu)) | xo;
    };
    cpu.gpr[20] = 0x1122334455667788ull;
    if (!cpu.step(std_(20, 0, 0x140u))) X360_TEST_FAIL();
    std::uint64_t doubleword = 0;
    if (!cpu.memory.read64(0x140u, doubleword) ||
        doubleword != 0x1122334455667788ull) X360_TEST_FAIL();
    cpu.gpr[21] = 0xffffffffffffffffull;
    if (!cpu.step(ld(21, 0, 0x140u)) ||
        cpu.gpr[21] != 0x1122334455667788ull) X360_TEST_FAIL();
    cpu.gpr[22] = 0x180u;
    if (!cpu.step(std_(20, 22, 0x20u, 1u)) ||
        cpu.gpr[22] != 0x1a0u) X360_TEST_FAIL();
    cpu.gpr[22] = 0x180u;
    if (!cpu.step(ld(23, 22, 0x20u, 1u)) ||
        cpu.gpr[23] != 0x1122334455667788ull || cpu.gpr[22] != 0x1a0u) X360_TEST_FAIL();
    const auto ds_fault_pc = cpu.pc;
    cpu.gpr[22] = 0x00100000u;
    if (cpu.step_detailed(ld(23, 22, 0x20u, 1u)) != StepResult::MemoryOutOfBounds ||
        cpu.pc != ds_fault_pc || cpu.gpr[22] != 0x00100000u) X360_TEST_FAIL();
    if (cpu.step_detailed(ld(23, 0, 0u, 1u)) != StepResult::InvalidForm ||
        cpu.pc != ds_fault_pc) X360_TEST_FAIL();
    if (cpu.step_detailed(std_(20, 0, 0u, 1u)) != StepResult::InvalidForm ||
        cpu.pc != ds_fault_pc) X360_TEST_FAIL();
    if (!cpu.memory.write32(0x150u, 0x80000001u) ||
        !cpu.step(ld(24, 0, 0x150u, 2u)) ||
        cpu.gpr[24] != 0xffffffff80000001ull) X360_TEST_FAIL();
    if (!cpu.memory.write32(0x154u, 0x7fffffffu) ||
        !cpu.step(ld(25, 0, 0x154u, 2u)) ||
        cpu.gpr[25] != 0x7fffffffull) X360_TEST_FAIL();
    const auto lwa_fault_pc = cpu.pc;
    cpu.gpr[26] = 0x00100000u;
    if (cpu.step_detailed(ld(24, 26, 0u, 2u)) != StepResult::MemoryOutOfBounds ||
        cpu.pc != lwa_fault_pc || cpu.gpr[24] != 0xffffffff80000001ull) X360_TEST_FAIL();
    if (cpu.step_detailed(ld(24, 0, 0u, 3u)) != StepResult::InvalidForm ||
        cpu.pc != lwa_fault_pc) X360_TEST_FAIL();
    std::uint64_t boundary_value = 0;
    if (cpu.memory.read64_checked(0x000ffff8u, boundary_value) != MemoryAccessResult::Success ||
        cpu.memory.read64_checked(0x00100000u, boundary_value) != MemoryAccessResult::OutOfBounds ||
        cpu.memory.read64_checked(0x000ffffcu, boundary_value) != MemoryAccessResult::Misaligned) X360_TEST_FAIL();
    // Halfword loads/stores use big-endian order and distinguish zero/sign extension.
    cpu.gpr[9] = 0x000080feu;
    if (!cpu.step((44u << 26u) | (9u << 21u) | 0x108u)) X360_TEST_FAIL(); // sth
    if (!cpu.step((40u << 26u) | (10u << 21u) | 0x108u) || cpu.gpr[10] != 0x80feu) X360_TEST_FAIL(); // lhz
    if (!cpu.step((42u << 26u) | (11u << 21u) | 0x108u) ||
        cpu.gpr[11] != 0xffffffffffff80feull) X360_TEST_FAIL(); // lha
    // Update halfword forms update RA only after a successful aligned read.
    cpu.gpr[19] = 0x100u;
    cpu.gpr[20] = 0xfeedfacecafebeefull;
    if (!cpu.step((41u << 26u) | (20u << 21u) | (19u << 16u) | 8u) ||
        cpu.gpr[20] != 0x80feu || cpu.gpr[19] != 0x108u) X360_TEST_FAIL(); // lhzu
    cpu.gpr[19] = 0x100u;
    cpu.gpr[21] = 0u;
    if (!cpu.step((43u << 26u) | (21u << 21u) | (19u << 16u) | 8u) ||
        cpu.gpr[21] != 0xffffffffffff80feull || cpu.gpr[19] != 0x108u) X360_TEST_FAIL(); // lhau
    const auto halfword_update_pc = cpu.pc;
    cpu.gpr[19] = 0x100u; cpu.gpr[20] = 0x1234u;
    if (cpu.step_detailed((41u << 26u) | (20u << 21u) | (19u << 16u) | 9u) !=
            StepResult::MemoryMisaligned ||
        cpu.gpr[19] != 0x100u || cpu.gpr[20] != 0x1234u ||
        cpu.pc != halfword_update_pc) X360_TEST_FAIL();
    if (cpu.step_detailed((43u << 26u) | (20u << 21u)) !=
            StepResult::InvalidForm ||
        cpu.gpr[19] != 0x100u || cpu.pc != halfword_update_pc) X360_TEST_FAIL();
    if (cpu.step_detailed((41u << 26u) | (19u << 21u) | (19u << 16u)) !=
            StepResult::InvalidForm ||
        cpu.gpr[19] != 0x100u || cpu.pc != halfword_update_pc) X360_TEST_FAIL();
    const auto halfword_pc = cpu.pc;
    if (cpu.step((40u << 26u) | (12u << 21u) | 0x109u) || cpu.pc != halfword_pc) X360_TEST_FAIL();
    // Loads replace the entire GPR with the architecturally extended value.
    if (!cpu.memory.write8(0x10cu, 0x80u) ||
        !cpu.memory.write32(0x110u, 0x89abcdefu)) X360_TEST_FAIL();
    cpu.gpr[13] = 0xffffffffffffffffull;
    if (!cpu.step((34u << 26u) | (13u << 21u) | 0x10cu) ||
        cpu.gpr[13] != 0x80u) X360_TEST_FAIL(); // lbz zero-extends
    cpu.gpr[14] = 0xffffffffffffffffull;
    if (!cpu.step((40u << 26u) | (14u << 21u) | 0x108u) ||
        cpu.gpr[14] != 0x80feu) X360_TEST_FAIL(); // lhz zero-extends
    cpu.gpr[15] = 0x123456789abcdef0ull;
    if (!cpu.step((42u << 26u) | (15u << 21u) | 0x108u) ||
        cpu.gpr[15] != 0xffffffffffff80feull) X360_TEST_FAIL(); // lha sign-extends
    cpu.gpr[16] = 0xffffffffffffffffull;
    if (!cpu.step((32u << 26u) | (16u << 21u) | 0x110u) ||
        cpu.gpr[16] != 0x89abcdefu) X360_TEST_FAIL(); // lwz zero-extends
    const auto pc_before_fault = cpu.pc;
    if (cpu.step((32u << 26u) | (9u << 21u) | 0xffffu) || cpu.pc != pc_before_fault) X360_TEST_FAIL();
    // Byte accesses at the final RAM byte succeed; the first byte past RAM faults atomically.
    cpu.gpr[2] = 0x00100000u;
    if (!cpu.memory.write8(0x000fffffu, 0x5au)) X360_TEST_FAIL();
    cpu.gpr[17] = 0xffffffffffffffffull;
    if (!cpu.step((34u << 26u) | (17u << 21u) | (2u << 16u) | 0xffffu) ||
        cpu.gpr[17] != 0x5au) X360_TEST_FAIL();
    cpu.gpr[17] = 0xabcdef0123456789ull;
    const auto final_byte_fault_pc = cpu.pc;
    if (cpu.step_detailed((34u << 26u) | (17u << 21u) | (2u << 16u)) !=
            StepResult::MemoryOutOfBounds ||
        cpu.gpr[17] != 0xabcdef0123456789ull || cpu.pc != final_byte_fault_pc) X360_TEST_FAIL();
    cpu.gpr[18] = 0x123456789abcdef0ull;
    if (cpu.step_detailed((38u << 26u) | (18u << 21u) | (2u << 16u)) !=
            StepResult::MemoryOutOfBounds || cpu.pc != final_byte_fault_pc) X360_TEST_FAIL();
    std::uint8_t final_byte = 0;
    if (!cpu.memory.read8(0x000fffffu, final_byte) || final_byte != 0x5au) X360_TEST_FAIL();
    // Update-form byte loads/stores update RA only after a successful access.
    cpu.gpr[3] = 0x120u;
    cpu.gpr[4] = 0xfeedfacecafebeefull;
    if (!cpu.memory.write8(0x125u, 0xa7u) ||
        !cpu.step((35u << 26u) | (4u << 21u) | (3u << 16u) | 5u) ||
        cpu.gpr[4] != 0xa7u || cpu.gpr[3] != 0x125u) X360_TEST_FAIL(); // lbzu
    cpu.gpr[3] = 0x130u;
    cpu.gpr[5] = 0x123456789abcde6bu;
    if (!cpu.step((39u << 26u) | (5u << 21u) | (3u << 16u) | 3u) ||
        cpu.gpr[3] != 0x133u) X360_TEST_FAIL(); // stbu
    std::uint8_t update_byte = 0;
    if (!cpu.memory.read8(0x133u, update_byte) || update_byte != 0x6bu) X360_TEST_FAIL();
    const auto byte_update_pc = cpu.pc;
    cpu.gpr[3] = 0x000fffffu; cpu.gpr[4] = 0x55u;
    if (cpu.step_detailed((35u << 26u) | (4u << 21u) | (3u << 16u) | 1u) !=
            StepResult::MemoryOutOfBounds ||
        cpu.gpr[3] != 0x000fffffu || cpu.gpr[4] != 0x55u || cpu.pc != byte_update_pc) X360_TEST_FAIL();
    if (cpu.step_detailed((35u << 26u) | (3u << 21u) | (3u << 16u)) !=
            StepResult::InvalidForm ||
        cpu.gpr[3] != 0x000fffffu || cpu.pc != byte_update_pc) X360_TEST_FAIL();
    if (cpu.step_detailed((39u << 26u) | (5u << 21u) | 1u) !=
            StepResult::InvalidForm || cpu.gpr[3] != 0x000fffffu ||
        cpu.pc != byte_update_pc) X360_TEST_FAIL();
    cpu.gpr[5] = 0x77u;
    if (cpu.step_detailed((39u << 26u) | (5u << 21u) | (3u << 16u) | 1u) !=
            StepResult::MemoryOutOfBounds ||
        cpu.gpr[3] != 0x000fffffu || cpu.pc != byte_update_pc) X360_TEST_FAIL();
    // Byte stores truncate to eight bits, preserve adjacent bytes, and allow unaligned addresses.
    cpu.gpr[9] = 0x123456789abcdef0ull;
    if (!cpu.step((38u << 26u) | (9u << 21u) | 0x113u)) X360_TEST_FAIL(); // stb
    std::uint8_t stored_byte = 0;
    if (!cpu.memory.read8(0x113u, stored_byte) || stored_byte != 0xf0u) X360_TEST_FAIL();
    if (!cpu.memory.read8(0x112u, stored_byte) || stored_byte != 0xcdu) X360_TEST_FAIL();
    cpu.gpr[10] = 0xffffffffffffffffull;
    if (!cpu.step((34u << 26u) | (10u << 21u) | 0x113u) ||
        cpu.gpr[10] != 0xf0u) X360_TEST_FAIL(); // lbz clears all upper bits
    // Halfword stores keep the low 16 bits in big-endian byte order.
    cpu.gpr[9] = 0x112233445566a1b2ull;
    if (!cpu.step((44u << 26u) | (9u << 21u) | 0x114u)) X360_TEST_FAIL();
    std::uint8_t high_byte = 0, low_byte = 0;
    if (!cpu.memory.read8(0x114u, high_byte) ||
        !cpu.memory.read8(0x115u, low_byte) ||
        high_byte != 0xa1u || low_byte != 0xb2u) X360_TEST_FAIL();
    cpu.gpr[10] = 0u;
    if (!cpu.step((40u << 26u) | (10u << 21u) | 0x114u) ||
        cpu.gpr[10] != 0xa1b2u) X360_TEST_FAIL();
    // sthu stores the low halfword and updates RA only after success.
    cpu.gpr[3] = 0x120u; cpu.gpr[9] = 0xdeadbeef1234a1b2ull;
    if (cpu.step_detailed((45u << 26u) | (9u << 21u) | (3u << 16u) | 2u) !=
            StepResult::Executed || cpu.gpr[3] != 0x122u) X360_TEST_FAIL();
    if (!cpu.memory.read8(0x122u, high_byte) ||
        !cpu.memory.read8(0x123u, low_byte) ||
        high_byte != 0xa1u || low_byte != 0xb2u) X360_TEST_FAIL();
    const auto sthu_fault_pc = cpu.pc;
    cpu.gpr[3] = 0x121u;
    if (cpu.step_detailed((45u << 26u) | (9u << 21u) | (3u << 16u)) !=
            StepResult::MemoryMisaligned ||
        cpu.gpr[3] != 0x121u || cpu.pc != sthu_fault_pc) X360_TEST_FAIL();
    if (cpu.step_detailed((45u << 26u) | (9u << 21u)) !=
            StepResult::InvalidForm || cpu.pc != sthu_fault_pc) X360_TEST_FAIL();
    cpu.gpr[3] = 0x100000u;
    if (cpu.step_detailed((45u << 26u) | (9u << 21u) | (3u << 16u)) !=
            StepResult::MemoryOutOfBounds ||
        cpu.gpr[3] != 0x100000u || cpu.pc != sthu_fault_pc) X360_TEST_FAIL();
    // lmw/stmw transfer a consecutive range of GPRs in big-endian words.
    for (unsigned reg = 28u; reg < 32u; ++reg)
        cpu.gpr[reg] = 0x10203040u + (reg - 28u);
    if (cpu.step_detailed((47u << 26u) | (28u << 21u) | 0x180u) !=
            StepResult::Executed) X360_TEST_FAIL();
    std::uint32_t multiple_word = 0u;
    if (!cpu.memory.read32(0x180u, multiple_word) || multiple_word != 0x10203040u ||
        !cpu.memory.read32(0x18cu, multiple_word) || multiple_word != 0x10203043u)
        X360_TEST_FAIL();
    for (unsigned reg = 28u; reg < 32u; ++reg) cpu.gpr[reg] = 0u;
    if (cpu.step_detailed((46u << 26u) | (28u << 21u) | 0x180u) !=
            StepResult::Executed) X360_TEST_FAIL();
    for (unsigned reg = 28u; reg < 32u; ++reg)
        if (cpu.gpr[reg] != 0x10203040u + (reg - 28u)) X360_TEST_FAIL();
    const auto multiple_fault_pc = cpu.pc;
    cpu.gpr[3] = 0x181u;
    if (cpu.step_detailed((46u << 26u) | (28u << 21u) | (3u << 16u)) !=
            StepResult::MemoryMisaligned || cpu.pc != multiple_fault_pc) X360_TEST_FAIL();
    cpu.gpr[3] = 0xffff4u;
    cpu.gpr[28] = 0xabcdef01u;
    if (cpu.step_detailed((47u << 26u) | (28u << 21u) | (3u << 16u)) !=
            StepResult::MemoryOutOfBounds ||
        cpu.gpr[28] != 0xabcdef01u || cpu.pc != multiple_fault_pc) X360_TEST_FAIL();
    cpu.gpr[28] = 0x55667788u;
    if (cpu.step_detailed((46u << 26u) | (28u << 21u) | (3u << 16u)) !=
            StepResult::MemoryOutOfBounds ||
        cpu.gpr[28] != 0x55667788u || cpu.pc != multiple_fault_pc) X360_TEST_FAIL();
    const std::uint32_t branch_pc = static_cast<std::uint32_t>(cpu.pc);
    if (!cpu.step((18u << 26u) | 9u) || cpu.pc != branch_pc + 8u || cpu.lr != branch_pc + 4u) X360_TEST_FAIL();
    // X-form integer arithmetic and logical instructions.
    cpu.gpr[10] = 19u; cpu.gpr[11] = 7u;
    const auto xform = [](unsigned rt, unsigned ra, unsigned rb, unsigned xo) {
        return (31u << 26u) | (rt << 21u) | (ra << 16u) | (rb << 11u) | (xo << 1u);
    };
    if (!cpu.step(xform(12, 10, 11, 266)) || cpu.gpr[12] != 26u) X360_TEST_FAIL();
    if (!cpu.step(xform(13, 11, 10, 40)) || cpu.gpr[13] != 12u) X360_TEST_FAIL();
    if (!cpu.step(xform(10, 14, 11, 28)) || cpu.gpr[14] != 3u) X360_TEST_FAIL();
    if (!cpu.step(xform(10, 15, 11, 444)) || cpu.gpr[15] != 23u) X360_TEST_FAIL();
    if (!cpu.step(xform(10, 16, 11, 316)) || cpu.gpr[16] != 20u) X360_TEST_FAIL();
    // sraw must set CA when any one bit is shifted out, including all
    // 32 source bits when the shift amount is 32 or greater.
    cpu.xer = 0u; cpu.gpr[10] = 0xffffffffu; cpu.gpr[11] = 32u;
    if (!cpu.step(xform(10, 12, 11, 792)) ||
        cpu.gpr[12] != 0xffffffffffffffffull ||
        (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x80000000u; cpu.gpr[11] = 63u;
    if (!cpu.step(xform(10, 12, 11, 792)) ||
        cpu.gpr[12] != 0xffffffffffffffffull ||
        (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x80000000u; cpu.gpr[11] = 32u;
    if (!cpu.step(xform(10, 12, 11, 792)) ||
        cpu.gpr[12] != 0xffffffffffffffffull ||
        (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x7fffffffu; cpu.gpr[11] = 32u;
    if (!cpu.step(xform(10, 12, 11, 792)) ||
        cpu.gpr[12] != 0u || (cpu.xer & 0x20000000u) != 0u)
        X360_TEST_FAIL();


    // neg uses the architectural RT destination and RA source fields.
    cpu.xer = 0u;
    cpu.gpr[12] = 5u;
    if (!cpu.step(xform(10, 12, 0, 104)) ||
        cpu.gpr[10] != 0xfffffffffffffffbull) X360_TEST_FAIL();
    cpu.gpr[12] = 0x8000000000000000ull;
    if (!cpu.step(xform(11, 12, 0, 104) | 1u) ||
        cpu.gpr[11] != 0x8000000000000000ull ||
        ((cpu.cr >> 28u) & 0xfu) != 8u) X360_TEST_FAIL();
    cpu.gpr[12] = 0u;
    if (!cpu.step(xform(13, 12, 0, 104) | 1u) ||
        cpu.gpr[13] != 0u || ((cpu.cr >> 28u) & 0xfu) != 2u) X360_TEST_FAIL();
    const auto neg_invalid_pc = cpu.pc;
    if (cpu.step(xform(14, 12, 1, 104)) || cpu.pc != neg_invalid_pc) X360_TEST_FAIL();

    // nego sets OV on the signed minimum and keeps SO sticky on later success.
    cpu.xer = 0u; cpu.gpr[12] = 0x8000000000000000ull;
    if (!cpu.step(xform(15, 12, 0, 616) | 1u) ||
        cpu.gpr[15] != 0x8000000000000000ull ||
        (cpu.xer & 0xc0000000u) != 0xc0000000u ||
        ((cpu.cr >> 28u) & 0xfu) != 9u) X360_TEST_FAIL();
    cpu.xer = 0xc0000000u; cpu.gpr[12] = 5u;
    if (!cpu.step(xform(16, 12, 0, 616)) ||
        cpu.gpr[16] != 0xfffffffffffffffbull ||
        (cpu.xer & 0xc0000000u) != 0x80000000u) X360_TEST_FAIL();
    const auto nego_invalid_pc = cpu.pc;
    if (cpu.step(xform(17, 12, 1, 616)) || cpu.pc != nego_invalid_pc) X360_TEST_FAIL();

    // popcntb reads RS, writes RA, and does not have a record form.
    cpu.xer = 0u;
    cpu.cr = 0x12345678u;
    cpu.gpr[10] = 0xff00f00f01020408ull;
    if (!cpu.step(xform(10, 12, 0, 122)) ||
        cpu.gpr[12] != 0x0800040401010101ull ||
        cpu.cr != 0x12345678u) X360_TEST_FAIL();
    cpu.gpr[11] = 0xffffffffffffffffull;
    if (!cpu.step(xform(11, 13, 0, 122)) ||
        cpu.gpr[13] != 0x0808080808080808ull ||
        cpu.cr != 0x12345678u) X360_TEST_FAIL();
    const auto popcntb_invalid_pc = cpu.pc;
    if (cpu.step(xform(11, 14, 0, 122) | 1u) || cpu.pc != popcntb_invalid_pc) X360_TEST_FAIL();
    if (cpu.step(xform(11, 14, 1, 122)) || cpu.pc != popcntb_invalid_pc) X360_TEST_FAIL();

    // popcntw independently counts the high and low 32-bit words.
    cpu.gpr[10] = 0xffffffff0000000full;
    if (!cpu.step(xform(10, 12, 0, 378)) ||
        cpu.gpr[12] != 0x0000002000000004ull) X360_TEST_FAIL();
    cpu.gpr[10] = 0x8000000000000001ull;
    if (!cpu.step(xform(10, 12, 0, 378)) ||
        cpu.gpr[12] != 0x0000000100000001ull) X360_TEST_FAIL();
    cpu.gpr[10] = 0u;
    if (!cpu.step(xform(10, 12, 0, 378)) || cpu.gpr[12] != 0u) X360_TEST_FAIL();
    const auto popcntw_invalid_pc = cpu.pc;
    if (cpu.step(xform(10, 12, 0, 378) | 1u) || cpu.pc != popcntw_invalid_pc) X360_TEST_FAIL();
    if (cpu.step(xform(10, 12, 1, 378)) || cpu.pc != popcntw_invalid_pc) X360_TEST_FAIL();

    // addo sets OV and sticky SO on signed overflow; Rc copies SO into CR0.
    cpu.xer = 0u;
    cpu.gpr[10] = 0x7fffffffffffffffull;
    cpu.gpr[11] = 1u;
    if (!cpu.step(xform(12, 10, 11, 778) | 1u) ||
        cpu.gpr[12] != 0x8000000000000000ull ||
        (cpu.xer & 0xc0000000u) != 0xc0000000u ||
        ((cpu.cr >> 28u) & 0xfu) != 9u) X360_TEST_FAIL();
    // A subsequent non-overflowing addo clears OV but keeps SO sticky.
    cpu.gpr[10] = 1u; cpu.gpr[11] = 1u;
    if (!cpu.step(xform(12, 10, 11, 778) | 1u) ||
        cpu.gpr[12] != 2u || (cpu.xer & 0xc0000000u) != 0x80000000u ||
        ((cpu.cr >> 28u) & 0xfu) != 5u) X360_TEST_FAIL();

    // subfo detects signed overflow for RB - RA.
    cpu.xer = 0u;
    cpu.gpr[10] = 0xffffffffffffffffull;
    cpu.gpr[11] = 0x7fffffffffffffffull;
    if (!cpu.step(xform(12, 10, 11, 552) | 1u) ||
        cpu.gpr[12] != 0x8000000000000000ull ||
        (cpu.xer & 0xc0000000u) != 0xc0000000u ||
        ((cpu.cr >> 28u) & 0xfu) != 9u) X360_TEST_FAIL();

    // Carry arithmetic: addc exposes unsigned carry-out in XER[CA].
    cpu.xer = 0u;
    cpu.gpr[10] = 0xffffffffffffffffull;
    cpu.gpr[11] = 1u;
    if (!cpu.step(xform(12, 10, 11, 10)) || cpu.gpr[12] != 0u ||
        (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 10u; cpu.gpr[11] = 7u;
    if (!cpu.step(xform(12, 10, 11, 10)) || cpu.gpr[12] != 17u ||
        (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();

    // adde/subfe add the incoming carry to their register arithmetic.
    cpu.xer = 0x20000000u; cpu.gpr[10] = 0xffffffffffffffffull; cpu.gpr[11] = 0u;
    if (!cpu.step(xform(12, 10, 11, 138)) || cpu.gpr[12] != 0u ||
        (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.xer = 0u; cpu.gpr[10] = 5u; cpu.gpr[11] = 7u;
    if (!cpu.step(xform(12, 10, 11, 138)) || cpu.gpr[12] != 12u ||
        (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();
    cpu.xer = 0x20000000u; cpu.gpr[10] = 3u; cpu.gpr[11] = 5u;
    if (!cpu.step(xform(12, 10, 11, 136)) || cpu.gpr[12] != 2u ||
        (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.xer = 0u; cpu.gpr[10] = 5u; cpu.gpr[11] = 3u;
    if (!cpu.step(xform(12, 10, 11, 136)) ||
        cpu.gpr[12] != 0xfffffffffffffffdull ||
        (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();

    // OE forms update OV and sticky SO while preserving the carry result.
    cpu.xer = 0x20000000u; cpu.gpr[10] = 0x7fffffffffffffffull; cpu.gpr[11] = 0u;
    if (!cpu.step(xform(12, 10, 11, 650)) ||
        cpu.gpr[12] != 0x8000000000000000ull ||
        (cpu.xer & 0xc0000000u) != 0xc0000000u) X360_TEST_FAIL(); // addeo overflow
    cpu.xer = 0x20000000u; cpu.gpr[10] = 1u; cpu.gpr[11] = 0x8000000000000000ull;
    if (!cpu.step(xform(12, 10, 11, 648)) ||
        cpu.gpr[12] != 0x7fffffffffffffffull ||
        (cpu.xer & 0xc0000000u) != 0xc0000000u) X360_TEST_FAIL(); // subfeo overflow
    cpu.xer = 0xc0000000u; cpu.gpr[10] = 2u; cpu.gpr[11] = 5u;
    if (!cpu.step(xform(12, 10, 11, 650)) ||
        cpu.gpr[12] != 7u || (cpu.xer & 0xc0000000u) != 0x80000000u) X360_TEST_FAIL();

    // subfc sets CA when RB >= RA and clears it when an unsigned borrow occurs.
    cpu.gpr[10] = 3u; cpu.gpr[11] = 5u;
    if (!cpu.step(xform(12, 10, 11, 8)) || cpu.gpr[12] != 2u ||
        (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 5u; cpu.gpr[11] = 3u;
    if (!cpu.step(xform(12, 10, 11, 8)) ||
        cpu.gpr[12] != 0xfffffffffffffffeull ||
        (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();

    // addze adds XER[CA]; addme adds XER[CA] - 1. Both refresh CA.
    cpu.xer = 0x20000000u;
    cpu.gpr[10] = 0xffffffffffffffffull;
    if (!cpu.step(xform(12, 10, 0, 202)) || cpu.gpr[12] != 0u ||
        (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 5u;
    if (!cpu.step(xform(12, 10, 0, 202)) || cpu.gpr[12] != 6u ||
        (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();
    cpu.xer = 0u; cpu.gpr[10] = 0u;
    if (!cpu.step(xform(12, 10, 0, 234)) ||
        cpu.gpr[12] != 0xffffffffffffffffull ||
        (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();
    cpu.xer = 0x20000000u;
    if (!cpu.step(xform(12, 10, 0, 234)) || cpu.gpr[12] != 0u ||
        (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();
    cpu.xer = 0u; cpu.gpr[10] = 5u;
    if (!cpu.step(xform(12, 10, 0, 234)) || cpu.gpr[12] != 4u ||
        (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    // subfze and subfme extend subtraction using the incoming CA.
    cpu.xer = 0u; cpu.gpr[10] = 5u;
    if (!cpu.step(xform(12, 10, 0, 200)) ||
        cpu.gpr[12] != 0xfffffffffffffffaull ||
        (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();
    cpu.xer = 0x20000000u; cpu.gpr[10] = 0u;
    if (!cpu.step(xform(12, 10, 0, 200)) || cpu.gpr[12] != 0u ||
        (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.xer = 0u; cpu.gpr[10] = 5u;
    if (!cpu.step(xform(12, 10, 0, 232)) ||
        cpu.gpr[12] != 0xfffffffffffffff9ull ||
        (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();

    // OE forms of addze/addme/subfze/subfme update OV and sticky SO.
    cpu.xer = 0x20000000u; cpu.gpr[10] = 0x7fffffffffffffffull;
    if (!cpu.step(xform(12, 10, 0, 714)) || cpu.gpr[12] != 0x8000000000000000ull ||
        (cpu.xer & 0xc0000000u) != 0xc0000000u) X360_TEST_FAIL();
    cpu.xer = 0u; cpu.gpr[10] = 0x8000000000000000ull;
    if (!cpu.step(xform(12, 10, 0, 746)) || cpu.gpr[12] != 0x7fffffffffffffffull ||
        (cpu.xer & 0xc0000000u) != 0xc0000000u) X360_TEST_FAIL();
    cpu.xer = 0x20000000u; cpu.gpr[10] = 0x8000000000000000ull;
    if (!cpu.step(xform(12, 10, 0, 712)) || cpu.gpr[12] != 0x8000000000000000ull ||
        (cpu.xer & 0xc0000000u) != 0xc0000000u) X360_TEST_FAIL();
    cpu.xer = 0u; cpu.gpr[10] = 0x7fffffffffffffffull;
    if (!cpu.step(xform(12, 10, 0, 744)) || cpu.gpr[12] != 0x7fffffffffffffffll ||
        (cpu.xer & 0xc0000000u) != 0xc0000000u) X360_TEST_FAIL();
    // A non-overflowing OE operation clears OV but preserves sticky SO.
    cpu.xer = 0xc0000000u; cpu.gpr[10] = 4u;
    if (!cpu.step(xform(12, 10, 0, 714) | 1u) || cpu.gpr[12] != 4u ||
        (cpu.xer & 0xc0000000u) != 0x80000000u ||
        ((cpu.cr >> 28u) & 0xfu) != 5u) X360_TEST_FAIL(); // addzeo Rc: GT + SO
    cpu.xer = 0xc0000000u; cpu.gpr[10] = 5u;
    if (!cpu.step(xform(12, 10, 0, 712) | 1u) ||
        cpu.gpr[12] != 0xfffffffffffffffaull ||
        (cpu.xer & 0xc0000000u) != 0x80000000u ||
        ((cpu.cr >> 28u) & 0xfu) != 9u) X360_TEST_FAIL(); // subfzeo: LT + SO
    cpu.xer = 0xe0000000u; cpu.gpr[10] = 5u;
    if (!cpu.step(xform(12, 10, 0, 746) | 1u) ||
        cpu.gpr[12] != 5u || (cpu.xer & 0xe0000000u) != 0x80000000u ||
        ((cpu.cr >> 28u) & 0xfu) != 5u) X360_TEST_FAIL(); // addmeo: GT + SO
    cpu.xer = 0xe0000000u; cpu.gpr[10] = 5u;
    if (!cpu.step(xform(12, 10, 0, 744) | 1u) ||
        cpu.gpr[12] != 0xfffffffffffffffaull ||
        (cpu.xer & 0xe0000000u) != 0x80000000u ||
        ((cpu.cr >> 28u) & 0xfu) != 9u) X360_TEST_FAIL(); // subfmeo: LT + SO
    cpu.xer = 0u; // Keep later CR0 tests independent of this block's sticky SO.

    // cntlzd counts leading zero bits across the complete 64-bit register.
    cpu.gpr[10] = 0u;
    if (!cpu.step(xform(10, 12, 0, 58)) || cpu.gpr[12] != 64u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x8000000000000000ull;
    if (!cpu.step(xform(10, 12, 0, 58)) || cpu.gpr[12] != 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x0000000100000000ull;
    if (!cpu.step(xform(10, 12, 0, 58)) || cpu.gpr[12] != 31u) X360_TEST_FAIL();
    cpu.gpr[10] = 1u;
    if (!cpu.step(xform(10, 12, 0, 58) | 1u) || cpu.gpr[12] != 63u ||
        ((cpu.cr >> 28u) & 0xfu) != 4u) X360_TEST_FAIL();

    // cntlzw counts leading zero bits in the low 32-bit word.
    cpu.gpr[10] = 0u;
    if (!cpu.step(xform(10, 12, 0, 26)) || cpu.gpr[12] != 32u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x80000000u;
    if (!cpu.step(xform(10, 12, 0, 26)) || cpu.gpr[12] != 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x00010000u;
    if (!cpu.step(xform(10, 12, 0, 26)) || cpu.gpr[12] != 15u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x00000001u;
    if (!cpu.step(xform(10, 12, 0, 26) | 1u) || cpu.gpr[12] != 31u ||
        ((cpu.cr >> 28u) & 0xfu) != 4u) X360_TEST_FAIL();

    // Word rotate/mask instructions operate on the low 32 bits and zero-extend.
    const auto rotate_mask = [](unsigned op, unsigned rs, unsigned ra,
                                unsigned sh, unsigned mb, unsigned me) {
        return (op << 26u) | (rs << 21u) | (ra << 16u) |
               (sh << 11u) | (mb << 6u) | (me << 1u);
    };
    cpu.gpr[10] = 0x12345678u;
    if (!cpu.step(rotate_mask(21, 10, 12, 8, 0, 31)) ||
        cpu.gpr[12] != 0x34567812u) X360_TEST_FAIL(); // rlwinm
    cpu.gpr[11] = 0xaaaaaaaau;
    if (!cpu.step(rotate_mask(20, 10, 11, 0, 0, 7)) ||
        cpu.gpr[11] != 0x12aaaaaau) X360_TEST_FAIL(); // rlwimi
    cpu.gpr[13] = 5u;
    if (!cpu.step(rotate_mask(23, 10, 14, 13, 0, 31)) ||
        cpu.gpr[14] != 0x468acf02u) X360_TEST_FAIL(); // rlwnm

    // Word shifts: logical shifts zero-extend and arithmetic shifts sign-extend.
    const auto shift_xform = [](unsigned rs, unsigned ra, unsigned rb, unsigned xo) {
        return (31u << 26u) | (rs << 21u) | (ra << 16u) | (rb << 11u) | (xo << 1u);
    };
    cpu.gpr[10] = 0x12345678u; cpu.gpr[11] = 8u;
    if (!cpu.step(shift_xform(10, 12, 11, 24)) || cpu.gpr[12] != 0x34567800u) X360_TEST_FAIL();
    if (!cpu.step(shift_xform(10, 13, 11, 536)) || cpu.gpr[13] != 0x00123456u) X360_TEST_FAIL();
    cpu.gpr[11] = 32u;
    if (!cpu.step(shift_xform(10, 14, 11, 24)) || cpu.gpr[14] != 0u) X360_TEST_FAIL();
    if (!cpu.step(shift_xform(10, 14, 11, 536)) || cpu.gpr[14] != 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x80000001u; cpu.gpr[11] = 1u; cpu.xer = 0u;
    if (!cpu.step(shift_xform(10, 15, 11, 792)) ||
        cpu.gpr[15] != 0xffffffffc0000000ull || (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.gpr[11] = 32u;
    if (!cpu.step(shift_xform(10, 16, 11, 792)) || cpu.gpr[16] != 0xffffffffffffffffull) X360_TEST_FAIL();
    cpu.gpr[10] = 0x8000000fu; cpu.xer = 0u;
    if (!cpu.step(shift_xform(10, 17, 4u, 824)) ||
        cpu.gpr[17] != 0xfffffffff8000000ull || (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    // srawi zero shift preserves the source and clears CA without changing SO/OV.
    cpu.gpr[10] = 0x80000001u; cpu.xer = 0xc0000000u;
    if (!cpu.step(shift_xform(10, 26, 0u, 824)) ||
        cpu.gpr[26] != 0xffffffff80000001ull ||
        (cpu.xer & 0xe0000000u) != 0xc0000000u) X360_TEST_FAIL();
    // Maximum immediate shift (31) checks both sign fill and discarded-bit CA.
    cpu.gpr[10] = 0x80000001u; cpu.xer = 0u;
    if (!cpu.step(shift_xform(10, 27, 31u, 824)) ||
        cpu.gpr[27] != 0xffffffffffffffffull ||
        (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x80000000u; cpu.xer = 0x20000000u;
    if (!cpu.step(shift_xform(10, 28, 31u, 824)) ||
        cpu.gpr[28] != 0xffffffffffffffffull ||
        (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();

    // Doubleword shifts use the low six bits; a set high shift bit produces zero.
    cpu.gpr[10] = 0x0123456789abcdefull; cpu.gpr[11] = 4u;
    if (!cpu.step(shift_xform(10, 18, 11, 27)) ||
        cpu.gpr[18] != 0x123456789abcdef0ull) X360_TEST_FAIL(); // sld
    if (!cpu.step(shift_xform(10, 19, 11, 539)) ||
        cpu.gpr[19] != 0x00123456789abcdeull) X360_TEST_FAIL(); // srd
    cpu.gpr[11] = 32u;
    if (!cpu.step(shift_xform(10, 20, 11, 27)) || cpu.gpr[20] != 0u) X360_TEST_FAIL();
    if (!cpu.step(shift_xform(10, 21, 11, 539)) || cpu.gpr[21] != 0u) X360_TEST_FAIL();

    // 64-bit arithmetic right shift sign-extends and records discarded one bits in CA.
    cpu.gpr[10] = 0x8000000000000001ull; cpu.gpr[11] = 1u; cpu.xer = 0u;
    if (!cpu.step(shift_xform(10, 22, 11, 794)) ||
        cpu.gpr[22] != 0xc000000000000000ull || (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x7fffffffffffffffull; cpu.gpr[11] = 4u; cpu.xer = 0u;
    if (!cpu.step(shift_xform(10, 23, 11, 794)) ||
        cpu.gpr[23] != 0x07ffffffffffffffull || (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();
    // The register shift count is the low six bits: 64 wraps to zero.
    cpu.gpr[10] = 0x8000000000000000ull; cpu.gpr[11] = 64u; cpu.xer = 0u;
    if (!cpu.step(shift_xform(10, 24, 11, 794)) ||
        cpu.gpr[24] != 0x8000000000000000ull || (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x8000000000000001ull; cpu.gpr[11] = 65u; cpu.xer = 0u;
    if (!cpu.step(shift_xform(10, 25, 11, 794)) ||
        cpu.gpr[25] != 0xc000000000000000ull || (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    // Shift by 63 exercises the highest valid mask bit without undefined shifts.
    cpu.gpr[10] = 0x8000000000000001ull; cpu.gpr[11] = 63u; cpu.xer = 0u;
    if (!cpu.step(shift_xform(10, 29, 11, 794)) ||
        cpu.gpr[29] != 0xffffffffffffffffull || (cpu.xer & 0x20000000u) == 0u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x8000000000000000ull; cpu.gpr[11] = 63u; cpu.xer = 0x20000000u;
    if (!cpu.step(shift_xform(10, 30, 11, 794)) ||
        cpu.gpr[30] != 0xffffffffffffffffull || (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();
    // A zero shift preserves the value and clears CA.
    cpu.gpr[10] = 0xfedcba9876543210ull; cpu.gpr[11] = 0u; cpu.xer = 0x20000000u;
    if (!cpu.step(shift_xform(10, 31, 11, 794)) ||
        cpu.gpr[31] != 0xfedcba9876543210ull || (cpu.xer & 0x20000000u) != 0u) X360_TEST_FAIL();

    // Sign-extension instructions extend the selected low-width value to 64 bits.
    const auto sign_extend_xform = [](unsigned rs, unsigned ra, unsigned xo, bool record = false) {
        return (31u << 26u) | (rs << 21u) | (ra << 16u) |
               (xo << 1u) | (record ? 1u : 0u);
    };
    cpu.gpr[10] = 0x123456789abc80ffull;
    if (!cpu.step(sign_extend_xform(10, 26, 954)) ||
        cpu.gpr[26] != 0xffffffffffffffffull) X360_TEST_FAIL(); // extsb
    cpu.gpr[10] = 0x123456789abc8001ull;
    if (!cpu.step(sign_extend_xform(10, 27, 922)) ||
        cpu.gpr[27] != 0xffffffffffff8001ull) X360_TEST_FAIL(); // extsh
    cpu.gpr[10] = 0x1234567880000001ull;
    if (!cpu.step(sign_extend_xform(10, 28, 986, true)) ||
        cpu.gpr[28] != 0xffffffff80000001ull ||
        ((cpu.cr >> 28u) & 0xfu) != 8u) X360_TEST_FAIL(); // extsw + Rc: LT, SO clear

    // Clear sticky SO before tests that assert compare/record CR nibbles without SO.
    cpu.xer = 0u;

    // Register compares target CR field 2 and preserve the other CR fields.
    cpu.gpr[20] = 3u; cpu.gpr[21] = 8u;
    const std::uint32_t cmp_reg = (31u << 26u) | (2u << 23u) |
                                  (20u << 16u) | (21u << 11u);
    if (!cpu.step(cmp_reg) || ((cpu.cr >> 20u) & 0xfu) != 8u) X360_TEST_FAIL();
    cpu.gpr[20] = 9u; cpu.gpr[21] = 8u;
    const std::uint32_t cmpl_reg = (31u << 26u) | (2u << 23u) |
                                   (20u << 16u) | (21u << 11u) | (32u << 1u);
    if (!cpu.step(cmpl_reg) || ((cpu.cr >> 20u) & 0xfu) != 4u) X360_TEST_FAIL();

    // Compare instructions reject the reserved bit 22 without changing CPU state.
    const auto reserved_compare_pc = cpu.pc;
    const auto reserved_compare_cr = cpu.cr;
    const std::uint32_t invalid_cmp_reg = cmp_reg | (1u << 22u);
    const std::uint32_t invalid_cmpl_reg = cmpl_reg | (1u << 22u);
    const std::uint32_t invalid_cmpi = (11u << 26u) | (20u << 16u) | 1u |
                                       (1u << 22u);
    const std::uint32_t invalid_cmpli = (10u << 26u) | (20u << 16u) | 1u |
                                        (1u << 22u);
    if (cpu.step_detailed(invalid_cmp_reg) != StepResult::InvalidForm ||
        cpu.step_detailed(invalid_cmpl_reg) != StepResult::InvalidForm ||
        cpu.step_detailed(invalid_cmpi) != StepResult::InvalidForm ||
        cpu.step_detailed(invalid_cmpli) != StepResult::InvalidForm ||
        cpu.pc != reserved_compare_pc || cpu.cr != reserved_compare_cr) X360_TEST_FAIL();

    // 64-bit unsigned register compare sees bits above the low word.
    cpu.gpr[20] = 0x0000000100000000ull;
    cpu.gpr[21] = 0x00000000ffffffffull;
    const std::uint32_t cmpld = (31u << 26u) | (2u << 23u) | (1u << 21u) |
                                (20u << 16u) | (21u << 11u) | (32u << 1u);
    if (!cpu.step(cmpld) || ((cpu.cr >> 20u) & 0xfu) != 4u) X360_TEST_FAIL();
    cpu.gpr[20] = 0x00000000ffffffffull;
    cpu.gpr[21] = 0x0000000100000000ull;
    if (!cpu.step(cmpld) || ((cpu.cr >> 20u) & 0xfu) != 8u) X360_TEST_FAIL();
    cpu.gpr[20] = cpu.gpr[21];
    if (!cpu.step(cmpld) || ((cpu.cr >> 20u) & 0xfu) != 2u) X360_TEST_FAIL();

    // cmpldi compares the full 64-bit register against a zero-extended immediate.
    cpu.gpr[22] = 0x0000000100000005ull;
    const std::uint32_t cmpldi = (10u << 26u) | (2u << 23u) | (1u << 21u) |
                                 (22u << 16u) | 0xffffu;
    if (!cpu.step(cmpldi) || ((cpu.cr >> 20u) & 0xfu) != 4u) X360_TEST_FAIL();
    cpu.gpr[22] = 5u;
    if (!cpu.step(cmpldi) || ((cpu.cr >> 20u) & 0xfu) != 8u) X360_TEST_FAIL();
    cpu.gpr[22] = 0xffffu;
    if (!cpu.step(cmpldi) || ((cpu.cr >> 20u) & 0xfu) != 2u) X360_TEST_FAIL();

    // Signed 64-bit register and immediate comparisons preserve the high word.
    cpu.gpr[20] = 0xffffffffffffffffull; // -1
    cpu.gpr[21] = 1u;
    const std::uint32_t cmpd = (31u << 26u) | (2u << 23u) | (1u << 21u) |
                               (20u << 16u) | (21u << 11u);
    if (!cpu.step(cmpd) || ((cpu.cr >> 20u) & 0xfu) != 8u) X360_TEST_FAIL();
    cpu.gpr[20] = 0x0000000100000000ull;
    cpu.gpr[21] = 0x00000000ffffffffull;
    if (!cpu.step(cmpd) || ((cpu.cr >> 20u) & 0xfu) != 4u) X360_TEST_FAIL();
    cpu.gpr[20] = 0x8000000000000000ull;
    cpu.gpr[21] = 0x8000000000000000ull;
    if (!cpu.step(cmpd) || ((cpu.cr >> 20u) & 0xfu) != 2u) X360_TEST_FAIL();
    cpu.gpr[22] = 0xffffffffffffffffull;
    const std::uint32_t cmpdi = (11u << 26u) | (2u << 23u) | (1u << 21u) |
                                (22u << 16u) | 1u;
    if (!cpu.step(cmpdi) || ((cpu.cr >> 20u) & 0xfu) != 8u) X360_TEST_FAIL();
    cpu.gpr[22] = 0x0000000100000001ull;
    if (!cpu.step(cmpdi) || ((cpu.cr >> 20u) & 0xfu) != 4u) X360_TEST_FAIL();
    cpu.gpr[22] = 1u;
    if (!cpu.step(cmpdi) || ((cpu.cr >> 20u) & 0xfu) != 2u) X360_TEST_FAIL();

    // Compare updates CR0; bc can consume its LT bit without touching CTR.
    cpu.gpr[17] = 5u;
    const std::uint32_t cmpi_lt = (11u << 26u) | (17u << 16u) | 7u;
    if (!cpu.step(cmpi_lt) || (cpu.cr >> 28u) != 8u) X360_TEST_FAIL();
    const auto conditional_pc = cpu.pc;
    const std::uint32_t bc_if_lt = (16u << 26u) | (12u << 21u) | 8u;
    if (!cpu.step(bc_if_lt) || cpu.pc != conditional_pc + 8u) X360_TEST_FAIL();

    // andi. writes CR0 EQ; a branch-on-false condition skips when EQ is set.
    cpu.gpr[18] = 0u;
    if (!cpu.step((28u << 26u) | (18u << 21u) | (19u << 16u) | 0xffffu) ||
        (cpu.cr >> 28u) != 2u) X360_TEST_FAIL();
    const auto eq_pc = cpu.pc;
    const std::uint32_t bc_if_not_lt = (16u << 26u) | (4u << 21u) | 8u;
    if (!cpu.step(bc_if_not_lt) || cpu.pc != eq_pc + 8u) X360_TEST_FAIL();

    // CTR-decrement branch: with CTR=2, bdnz-style BO=16 branches once.
    cpu.ctr = 2u;
    const auto ctr_pc = cpu.pc;
    const std::uint32_t bc_ctr_nonzero = (16u << 26u) | (16u << 21u) | 8u;
    if (!cpu.step(bc_ctr_nonzero) || cpu.ctr != 1u || cpu.pc != ctr_pc + 8u) X360_TEST_FAIL();

    // CTR is a 64-bit counter: decrementing zero wraps to UINT64_MAX,
    // which satisfies the bdnz-style nonzero test.
    cpu.ctr = 0u;
    const auto ctr_wrap_pc = cpu.pc;
    if (!cpu.step(bc_ctr_nonzero) || cpu.ctr != 0xffffffffffffffffull ||
        cpu.pc != ctr_wrap_pc + 8u) X360_TEST_FAIL();

    // A not-taken linked bc still decrements CTR when requested and writes LR.
    cpu.ctr = 1u; cpu.cr = 0u;
    const auto not_taken_pc = cpu.pc;
    const std::uint32_t bc_not_taken_link =
        (16u << 26u) | (16u << 21u) | (8u << 16u) | 8u | 1u;
    if (!cpu.step(bc_not_taken_link) || cpu.ctr != 0u ||
        cpu.pc != not_taken_pc + 4u || cpu.lr != not_taken_pc + 4u) X360_TEST_FAIL();

    // BO truth-table coverage: independently ignore/test CTR and CR,
    // including the CTR-zero sense and both CR-bit senses.
    const std::uint32_t bc_always = (16u << 26u) | (20u << 21u) | 8u;
    cpu.pc = 0x2000u; cpu.ctr = 7u; cpu.cr = 0u;
    if (!cpu.step(bc_always) || cpu.pc != 0x2008u || cpu.ctr != 7u) X360_TEST_FAIL();

    const std::uint32_t bc_ctr_zero = (16u << 26u) | (18u << 21u) | 8u;
    cpu.pc = 0x3000u; cpu.ctr = 1u;
    if (!cpu.step(bc_ctr_zero) || cpu.pc != 0x3008u || cpu.ctr != 0u) X360_TEST_FAIL();
    cpu.pc = 0x3000u; cpu.ctr = 2u;
    if (!cpu.step(bc_ctr_zero) || cpu.pc != 0x3004u || cpu.ctr != 1u) X360_TEST_FAIL();

    const std::uint32_t bc_cr_true = (16u << 26u) | (12u << 21u) | 8u;
    cpu.pc = 0x4000u; cpu.ctr = 9u; cpu.cr = 0x80000000u;
    if (!cpu.step(bc_cr_true) || cpu.pc != 0x4008u || cpu.ctr != 9u) X360_TEST_FAIL();
    cpu.pc = 0x4000u; cpu.cr = 0u;
    if (!cpu.step(bc_cr_true) || cpu.pc != 0x4004u || cpu.ctr != 9u) X360_TEST_FAIL();

    const std::uint32_t bc_cr_false = (16u << 26u) | (4u << 21u) | 8u;
    cpu.pc = 0x5000u; cpu.cr = 0u;
    if (!cpu.step(bc_cr_false) || cpu.pc != 0x5008u) X360_TEST_FAIL();
    cpu.pc = 0x5000u; cpu.cr = 0x80000000u;
    if (!cpu.step(bc_cr_false) || cpu.pc != 0x5004u) X360_TEST_FAIL();

    // Every BI value must address the architecturally numbered CR bit
    // (BI=0 is the most-significant bit); verify both taken and not-taken.
    for (unsigned bi = 0u; bi < 32u; ++bi) {
        const std::uint32_t bit_mask = std::uint32_t{1u} << (31u - bi);
        const std::uint32_t bc_selected_cr_bit =
            (16u << 26u) | (12u << 21u) | (bi << 16u) | 8u;
        cpu.pc = 0x9000u + static_cast<std::uint64_t>(bi) * 0x10u;
        cpu.ctr = 0x55u;
        cpu.cr = bit_mask;
        if (!cpu.step(bc_selected_cr_bit) ||
            cpu.pc != 0x9008u + static_cast<std::uint64_t>(bi) * 0x10u ||
            cpu.ctr != 0x55u) X360_TEST_FAIL();
        cpu.pc = 0x9000u + static_cast<std::uint64_t>(bi) * 0x10u;
        cpu.cr = 0u;
        if (!cpu.step(bc_selected_cr_bit) ||
            cpu.pc != 0x9004u + static_cast<std::uint64_t>(bi) * 0x10u ||
            cpu.ctr != 0x55u) X360_TEST_FAIL();
    }

    // A negative conditional-branch displacement is sign-extended from BD.
    const auto backward_branch_pc = cpu.pc;
    const std::uint32_t bc_backward =
        (16u << 26u) | (20u << 21u) | 0xfffcu;
    if (!cpu.step(bc_backward) || cpu.pc != backward_branch_pc - 4u) X360_TEST_FAIL();

    // Absolute conditional branches sign-extend BD to the full guest
    // address width and still update LR to the sequential address when LK=1.
    const std::uint32_t bc_absolute_negative =
        (16u << 26u) | (20u << 21u) | 0xfffcu | 2u | 1u;
    cpu.pc = 0x12340000u;
    const auto absolute_conditional_return = cpu.pc + 4u;
    if (!cpu.step(bc_absolute_negative) ||
        cpu.pc != 0xfffffffffffffffcull ||
        cpu.lr != absolute_conditional_return) X360_TEST_FAIL();

    // Relative branches use modulo-64-bit address arithmetic, including
    // guest PCs whose high bit is set or whose target wraps past UINT64_MAX.
    const std::uint32_t bc_forward =
        (16u << 26u) | (20u << 21u) | 8u;
    cpu.pc = 0x8000000000001000ull;
    if (!cpu.step(bc_forward) || cpu.pc != 0x8000000000001008ull) X360_TEST_FAIL();
    cpu.pc = 0xfffffffffffffff8ull;
    if (!cpu.step(bc_forward) || cpu.pc != 0u) X360_TEST_FAIL();

    // Unconditional relative branches use the same modulo-64-bit target
    // arithmetic and must not invoke signed overflow for high guest PCs.
    const std::uint32_t b_forward = (18u << 26u) | 8u;
    cpu.pc = 0x8000000000001000ull;
    if (!cpu.step(b_forward) || cpu.pc != 0x8000000000001008ull) X360_TEST_FAIL();
    cpu.pc = 0xfffffffffffffff8ull;
    if (!cpu.step(b_forward) || cpu.pc != 0u) X360_TEST_FAIL();

    // Absolute branch displacements are sign-extended; LK records the
    // sequential address even when the absolute target is negative.
    const std::uint32_t b_absolute_negative =
        (18u << 26u) | 0x03fffffcu | 2u | 1u;
    cpu.pc = 0x12340000u;
    const auto absolute_branch_return = cpu.pc + 4u;
    if (!cpu.step(b_absolute_negative) ||
        cpu.pc != 0xfffffffffffffffcull ||
        cpu.lr != absolute_branch_return) X360_TEST_FAIL();

    // bclrl branches to the old aligned LR, then stores the return address.
    cpu.lr = 0x2347u;
    const auto link_return_address = cpu.pc + 4u;
    const std::uint32_t bclrl = (19u << 26u) | (20u << 21u) | (16u << 1u) | 1u;
    if (!cpu.step(bclrl) || cpu.pc != 0x2344u || cpu.lr != link_return_address) X360_TEST_FAIL();
    // A failed CR condition falls through without changing LR.
    cpu.lr = 0x3457u; cpu.ctr = 2u; cpu.cr = 0u;
    const auto fallthrough_pc = cpu.pc;
    const std::uint32_t bclr_if_cr_bit_set = (19u << 26u) | (8u << 21u) | (16u << 1u);
    if (!cpu.step(bclr_if_cr_bit_set) || cpu.pc != fallthrough_pc + 4u ||
        cpu.lr != 0x3457u || cpu.ctr != 1u) X360_TEST_FAIL();

    // XL-form bclr shares the BO decision rules with bc and must
    // preserve the old LR target before applying an optional link update.
    const std::uint32_t bclr_ctr_zero = (19u << 26u) | (18u << 21u) | (16u << 1u);
    cpu.pc = 0x6000u; cpu.lr = 0x7003u; cpu.ctr = 1u; cpu.cr = 0u;
    if (!cpu.step(bclr_ctr_zero) || cpu.pc != 0x7000u || cpu.ctr != 0u ||
        cpu.lr != 0x7003u) X360_TEST_FAIL();
    cpu.pc = 0x6000u; cpu.lr = 0x7003u; cpu.ctr = 2u;
    if (!cpu.step(bclr_ctr_zero) || cpu.pc != 0x6004u || cpu.ctr != 1u) X360_TEST_FAIL();

    const std::uint32_t bclr_cr_true = (19u << 26u) | (12u << 21u) | (16u << 1u);
    cpu.pc = 0x6100u; cpu.lr = 0x7107u; cpu.ctr = 4u; cpu.cr = 0x80000000u;
    if (!cpu.step(bclr_cr_true) || cpu.pc != 0x7104u || cpu.ctr != 4u) X360_TEST_FAIL();
    cpu.pc = 0x6100u; cpu.lr = 0x7107u; cpu.cr = 0u;
    if (!cpu.step(bclr_cr_true) || cpu.pc != 0x6104u || cpu.lr != 0x7107u) X360_TEST_FAIL();

    // bcctr uses CTR only as its target: it must not decrement it, and
    // its CR predicate still controls whether the target is selected.
    const std::uint32_t bcctr_cr_true =
        (19u << 26u) | (12u << 21u) | (528u << 1u);
    cpu.pc = 0x6200u; cpu.ctr = 0x7207u; cpu.cr = 0x80000000u;
    if (!cpu.step(bcctr_cr_true) || cpu.pc != 0x7204u || cpu.ctr != 0x7207u) X360_TEST_FAIL();
    cpu.pc = 0x6200u; cpu.ctr = 0x7207u; cpu.cr = 0u;
    if (!cpu.step(bcctr_cr_true) || cpu.pc != 0x6204u || cpu.ctr != 0x7207u) X360_TEST_FAIL();

    // bcctr branches through the old CTR value; bctrl also writes LR.
    cpu.ctr = 0x4567u; cpu.cr = 0u;
    const auto ctr_target_return = cpu.pc + 4u;
    const std::uint32_t bctrl = (19u << 26u) | (20u << 21u) | (528u << 1u) | 1u;
    if (!cpu.step(bctrl) || cpu.pc != 0x4564u || cpu.lr != ctr_target_return) X360_TEST_FAIL();
    // bcctr rejects BO encodings that would request CTR decrement/testing.
    const auto bcctr_pc = cpu.pc;
    const std::uint32_t invalid_bcctr = (19u << 26u) | (528u << 1u);
    if (cpu.step(invalid_bcctr) || cpu.pc != bcctr_pc) X360_TEST_FAIL();

    // XL-form branch reserved bits must fault before changing LR, CTR, CR, or PC.
    cpu.lr = 0x5678u; cpu.ctr = 0x1234u; cpu.cr = 0x89abcdefu;
    const auto invalid_xl_pc = cpu.pc;
    const auto invalid_xl_lr = cpu.lr;
    const auto invalid_xl_ctr = cpu.ctr;
    const auto invalid_xl_cr = cpu.cr;
    const std::uint32_t invalid_bclr_reserved =
        (19u << 26u) | (20u << 21u) | (16u << 1u) | (1u << 13u);
    const std::uint32_t invalid_bcctr_reserved =
        (19u << 26u) | (20u << 21u) | (528u << 1u) | (1u << 15u);
    if (cpu.step_detailed(invalid_bclr_reserved) != StepResult::InvalidForm ||
        cpu.step_detailed(invalid_bcctr_reserved) != StepResult::InvalidForm ||
        cpu.pc != invalid_xl_pc || cpu.lr != invalid_xl_lr ||
        cpu.ctr != invalid_xl_ctr || cpu.cr != invalid_xl_cr) X360_TEST_FAIL();

    // CR logical operations address CR bits in architectural MSB-first order.
    const auto make_cr_logic = [](unsigned xo, unsigned bt, unsigned ba, unsigned bb) {
        return (19u << 26u) | (bt << 21u) | (ba << 16u) | (bb << 11u) | (xo << 1u);
    };
    cpu.pc = 0x7f10u; cpu.cr = 0x80000000u;
    if (!cpu.step(make_cr_logic(449u, 1u, 0u, 1u)) ||
        cpu.cr != 0xc0000000u || cpu.pc != 0x7f14u) X360_TEST_FAIL();
    cpu.cr = 0x80000000u;
    if (!cpu.step(make_cr_logic(193u, 2u, 0u, 1u)) ||
        cpu.cr != 0xa0000000u) X360_TEST_FAIL();
    const auto cr_logic_fault = cpu.cr;
    const auto cr_logic_pc = cpu.pc;
    if (cpu.step_detailed(make_cr_logic(257u, 3u, 0u, 1u) | 1u) != StepResult::InvalidForm ||
        cpu.pc != cr_logic_pc || cpu.cr != cr_logic_fault) X360_TEST_FAIL();

    // isel selects RA when the indexed CR bit is set, otherwise RB.
    const auto make_isel = [](unsigned rt, unsigned ra, unsigned rb, unsigned bc,
                              bool record = false) {
        return (31u << 26u) | (rt << 21u) | (ra << 16u) |
               (rb << 11u) | (bc << 6u) | (15u << 1u) |
               (record ? 1u : 0u);
    };
    cpu.cr = 0x80000000u;
    cpu.gpr[6] = 0x1111222233334444ull;
    cpu.gpr[7] = 0xaaaabbbbccccddddull;
    if (!cpu.step(make_isel(8u, 6u, 7u, 0u)) ||
        cpu.gpr[8] != cpu.gpr[6]) X360_TEST_FAIL();
    if (!cpu.step(make_isel(9u, 6u, 7u, 1u)) ||
        cpu.gpr[9] != cpu.gpr[7]) X360_TEST_FAIL();
    cpu.cr = 1u;
    cpu.gpr[0] = 0x123456789abcdef0ull;
    if (!cpu.step(make_isel(10u, 0u, 7u, 31u)) ||
        cpu.gpr[10] != cpu.gpr[0]) X360_TEST_FAIL();
    const auto isel_fault_pc = cpu.pc;
    const auto isel_fault_cr = cpu.cr;
    if (cpu.step_detailed(make_isel(11u, 6u, 7u, 0u, true)) != StepResult::InvalidForm ||
        cpu.pc != isel_fault_pc || cpu.cr != isel_fault_cr) X360_TEST_FAIL();

    // mcrxr transfers XER[SO,OV,CA] into a CR field and clears those XER flags.
    const auto make_mcrxr = [](unsigned bf) {
        return (31u << 26u) | (bf << 23u) | (512u << 1u);
    };
    cpu.cr = 0x12345678u; cpu.xer = 0xe1234567u;
    if (!cpu.step(make_mcrxr(3u)) || cpu.cr != 0x123e5678u ||
        cpu.xer != 0x01234567u) X360_TEST_FAIL();
    cpu.cr = 0x89abcdefu; cpu.xer = 0xa0000000u;
    if (!cpu.step(make_mcrxr(0u)) || cpu.cr != 0xa9abcdefu ||
        cpu.xer != 0u) X360_TEST_FAIL();
    cpu.cr = 0x76543210u; cpu.xer = 0x60000000u;
    const auto mcrxr_fault_pc = cpu.pc;
    if (cpu.step_detailed(make_mcrxr(2u) | (1u << 11u)) != StepResult::InvalidForm ||
        cpu.cr != 0x76543210u || cpu.xer != 0x60000000u ||
        cpu.pc != mcrxr_fault_pc) X360_TEST_FAIL();

    // sync/lwsync/ptesync and eieio are ordered no-ops in the current
    // single-threaded interpreter; reserved encodings must still be rejected.
    for (unsigned level = 0u; level <= 2u; ++level) {
        const std::uint32_t sync = (31u << 26u) | (level << 21u) | (598u << 1u);
        cpu.pc = 0x7f08u; cpu.cr = 0x13579bdfu; cpu.xer = 0x60000000u;
        if (!cpu.step(sync) || cpu.pc != 0x7f0cu ||
            cpu.cr != 0x13579bdfu || cpu.xer != 0x60000000u) X360_TEST_FAIL();
    }
    const std::uint32_t invalid_sync =
        (31u << 26u) | (3u << 21u) | (598u << 1u);
    cpu.pc = 0x7f08u;
    if (cpu.step_detailed(invalid_sync) != StepResult::InvalidForm ||
        cpu.pc != 0x7f08u) X360_TEST_FAIL();
    const std::uint32_t eieio = (31u << 26u) | (854u << 1u);
    cpu.pc = 0x7f08u; cpu.gpr[3] = 0xabcdefu;
    if (!cpu.step(eieio) || cpu.pc != 0x7f0cu || cpu.gpr[3] != 0xabcdefu)
        X360_TEST_FAIL();
    const auto eieio_fault_pc = cpu.pc;
    if (cpu.step_detailed(eieio | (1u << 16u)) != StepResult::InvalidForm ||
        cpu.pc != eieio_fault_pc) X360_TEST_FAIL();

    // isync advances the instruction stream without mutating architectural data state.
    const std::uint32_t isync = (19u << 26u) | (150u << 1u);
    cpu.pc = 0x7f10u; cpu.cr = 0x89abcdefu; cpu.xer = 0xe0000000u;
    cpu.gpr[7] = 0x123456789abcdef0ull; cpu.lr = 0x7654u; cpu.ctr = 9u;
    if (!cpu.step(isync) || cpu.pc != 0x7f14u ||
        cpu.cr != 0x89abcdefu || cpu.xer != 0xe0000000u ||
        cpu.gpr[7] != 0x123456789abcdef0ull || cpu.lr != 0x7654u ||
        cpu.ctr != 9u) X360_TEST_FAIL();
    const auto isync_fault_pc = cpu.pc;
    if (cpu.step_detailed(isync | (1u << 11u)) != StepResult::InvalidForm ||
        cpu.pc != isync_fault_pc) X360_TEST_FAIL();

    // Exercise all implemented CR logical operations with all input pairs.
    const unsigned cr_bt = 12u, cr_ba = 3u, cr_bb = 7u;
    const std::uint32_t cr_bt_mask = 1u << (31u - cr_bt);
    const std::uint32_t cr_ba_mask = 1u << (31u - cr_ba);
    const std::uint32_t cr_bb_mask = 1u << (31u - cr_bb);
    const unsigned cr_logic_xos[] = {33u, 129u, 193u, 225u, 257u, 289u, 417u, 449u};
    for (unsigned xo : cr_logic_xos) {
        for (unsigned pair = 0u; pair < 4u; ++pair) {
            const bool a = (pair & 2u) != 0u;
            const bool b = (pair & 1u) != 0u;
            std::uint32_t expected_cr = 0x5a5a5a5au & ~(cr_bt_mask | cr_ba_mask | cr_bb_mask);
            if (a) expected_cr |= cr_ba_mask;
            if (b) expected_cr |= cr_bb_mask;
            bool expected_bit = false;
            switch (xo) {
            case 33u: expected_bit = !(a || b); break;
            case 129u: expected_bit = a && !b; break;
            case 193u: expected_bit = a != b; break;
            case 225u: expected_bit = !(a && b); break;
            case 257u: expected_bit = a && b; break;
            case 289u: expected_bit = a == b; break;
            case 417u: expected_bit = a || !b; break;
            case 449u: expected_bit = a || b; break;
            }
            if (expected_bit) expected_cr |= cr_bt_mask;
            cpu.cr = 0x5a5a5a5au & ~(cr_bt_mask | cr_ba_mask | cr_bb_mask);
            if (a) cpu.cr |= cr_ba_mask;
            if (b) cpu.cr |= cr_bb_mask;
            cpu.pc = 0x7f18u;
            if (cpu.step_detailed(make_cr_logic(xo, cr_bt, cr_ba, cr_bb)) !=
                    StepResult::Executed ||
                cpu.cr != expected_cr || cpu.pc != 0x7f1cu)
                X360_TEST_FAIL();
        }
    }
    const auto cr_logic_fault_pc = cpu.pc;
    if (cpu.step_detailed(make_cr_logic(257u, cr_bt, cr_ba, cr_bb) | 1u) !=
            StepResult::InvalidForm || cpu.pc != cr_logic_fault_pc)
        X360_TEST_FAIL();

    // mcrf copies one CR nibble without changing any other field.
    const auto make_mcrf = [](unsigned bf, unsigned bfa) {
        return (19u << 26u) | (bf << 23u) | (bfa << 18u);
    };
    cpu.pc = 0x7f20u; cpu.cr = 0x12345678u;
    if (!cpu.step(make_mcrf(2u, 5u)) || cpu.cr != 0x12645678u ||
        cpu.pc != 0x7f24u) X360_TEST_FAIL();
    const auto mcrf_fault_cr = cpu.cr;
    const auto mcrf_fault_pc = cpu.pc;
    if (cpu.step_detailed(make_mcrf(1u, 6u) | 1u) != StepResult::InvalidForm ||
        cpu.pc != mcrf_fault_pc || cpu.cr != mcrf_fault_cr) X360_TEST_FAIL();

    // mfcr and mtcrf transfer the condition register and selected CR fields.
    const auto make_cr_transfer = [](unsigned xo, unsigned rt, unsigned mask) {
        return (31u << 26u) | (rt << 21u) | (mask << 12u) | (xo << 1u);
    };
    cpu.pc = 0x7f00u; cpu.cr = 0x9abcdef0u;
    if (!cpu.step(make_cr_transfer(19u, 4u, 0u)) ||
        cpu.gpr[4] != 0x9abcdef0u || cpu.pc != 0x7f04u) X360_TEST_FAIL();
    cpu.cr = 0x12345678u; cpu.gpr[5] = 0xaabbccddu;
    if (!cpu.step(make_cr_transfer(144u, 5u, 0x90u)) ||
        cpu.cr != 0xa23b5678u || cpu.pc != 0x7f08u) X360_TEST_FAIL();
    const auto cr_fault_pc = cpu.pc;
    const auto cr_fault_value = cpu.cr;
    if (cpu.step_detailed(make_cr_transfer(19u, 4u, 1u)) != StepResult::InvalidForm ||
        cpu.step_detailed(make_cr_transfer(144u, 5u, 0x80u) | 1u) != StepResult::InvalidForm ||
        cpu.pc != cr_fault_pc || cpu.cr != cr_fault_value) X360_TEST_FAIL();

    // mfspr/mtspr expose the supported XER, LR and CTR state.
    const auto make_spr = [](unsigned xo, unsigned rt, unsigned spr) {
        return (31u << 26u) | (rt << 21u) |
               ((spr & 31u) << 16u) | (((spr >> 5u) & 31u) << 11u) |
               (xo << 1u);
    };
    cpu.pc = 0x8000u; cpu.xer = 0xa0000000u;
    if (!cpu.step(make_spr(339u, 5u, 1u)) ||
        cpu.gpr[5] != 0xa0000000u || cpu.pc != 0x8004u) X360_TEST_FAIL();
    cpu.gpr[6] = 0x60000000u;
    if (!cpu.step(make_spr(467u, 6u, 1u)) ||
        cpu.xer != 0x60000000u || cpu.pc != 0x8008u) X360_TEST_FAIL();
    cpu.lr = 0x12345678u;
    if (!cpu.step(make_spr(339u, 7u, 8u)) ||
        cpu.gpr[7] != 0x12345678u) X360_TEST_FAIL();
    cpu.gpr[8] = 0x87654321u;
    if (!cpu.step(make_spr(467u, 8u, 8u)) ||
        cpu.lr != 0x87654321u) X360_TEST_FAIL();
    cpu.ctr = 0xabcdef00u;
    if (!cpu.step(make_spr(339u, 9u, 9u)) ||
        cpu.gpr[9] != 0xabcdef00u) X360_TEST_FAIL();
    cpu.gpr[10] = 0x76543210u;
    if (!cpu.step(make_spr(467u, 10u, 9u)) ||
        cpu.ctr != 0x76543210u) X360_TEST_FAIL();
    const auto spr_fault_pc = cpu.pc;
    const auto spr_fault_xer = cpu.xer;
    if (cpu.step_detailed(make_spr(339u, 11u, 7u)) != StepResult::InvalidInstruction ||
        cpu.step_detailed(make_spr(467u, 11u, 7u) | 1u) != StepResult::InvalidForm ||
        cpu.pc != spr_fault_pc || cpu.xer != spr_fault_xer) X360_TEST_FAIL();

    // Indexed lwzx/lwzux and lbzx/lbzux use RA+RB and commit update RA
    // only after a successful access.
    PpcCpu indexed_cpu;
    indexed_cpu.gpr[3] = 0x100u; indexed_cpu.gpr[4] = 4u;
    indexed_cpu.gpr[5] = 0xfeedfaceu;
    if (!indexed_cpu.memory.write32(0x104u, 0x89abcdefu)) X360_TEST_FAIL();
    const auto make_indexed = [](unsigned rt, unsigned ra, unsigned rb, unsigned xo) {
        return (31u << 26u) | (rt << 21u) | (ra << 16u) | (rb << 11u) | (xo << 1u);
    };
    // Byte-reversed indexed transfers reverse bytes within halfword/word/doubleword.
    indexed_cpu.pc = 0u; indexed_cpu.gpr[3] = 0x190u; indexed_cpu.gpr[4] = 0u;
    if (!indexed_cpu.memory.write16(0x190u, 0x1234u) ||
        !indexed_cpu.memory.write32(0x194u, 0x11223344u) ||
        !indexed_cpu.memory.write64(0x198u, 0x0102030405060708ull)) X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(15u, 3u, 4u, 790u)) != StepResult::Executed ||
        indexed_cpu.gpr[15] != 0x3412u) X360_TEST_FAIL();
    indexed_cpu.gpr[4] = 4u;
    if (indexed_cpu.step_detailed(make_indexed(15u, 3u, 4u, 534u)) != StepResult::Executed ||
        indexed_cpu.gpr[15] != 0x44332211u) X360_TEST_FAIL();
    indexed_cpu.gpr[4] = 8u;
    if (indexed_cpu.step_detailed(make_indexed(15u, 3u, 4u, 532u)) != StepResult::Executed ||
        indexed_cpu.gpr[15] != 0x0807060504030201ull) X360_TEST_FAIL();
    indexed_cpu.gpr[4] = 0u; indexed_cpu.gpr[16] = 0xa1b2c3d4u;
    if (indexed_cpu.step_detailed(make_indexed(16u, 3u, 4u, 918u)) != StepResult::Executed)
        X360_TEST_FAIL();
    std::uint16_t reverse_half = 0u;
    std::uint32_t reverse_word = 0u;
    std::uint64_t reverse_double = 0u;
    if (!indexed_cpu.memory.read16(0x190u, reverse_half) || reverse_half != 0xd4c3u)
        X360_TEST_FAIL();
    indexed_cpu.gpr[4] = 4u;
    if (indexed_cpu.step_detailed(make_indexed(16u, 3u, 4u, 662u)) != StepResult::Executed)
        X360_TEST_FAIL();
    if (!indexed_cpu.memory.read32(0x194u, reverse_word) || reverse_word != 0xd4c3b2a1u)
        X360_TEST_FAIL();
    indexed_cpu.gpr[4] = 8u; indexed_cpu.gpr[16] = 0x1020304050607080ull;
    if (indexed_cpu.step_detailed(make_indexed(16u, 3u, 4u, 660u)) != StepResult::Executed)
        X360_TEST_FAIL();
    if (!indexed_cpu.memory.read64(0x198u, reverse_double) ||
        reverse_double != 0x8070605040302010ull) X360_TEST_FAIL();
    indexed_cpu.gpr[4] = 1u; indexed_cpu.pc = 0x70u;
    indexed_cpu.gpr[15] = 0xfeedfaceu;
    if (indexed_cpu.step_detailed(make_indexed(15u, 3u, 4u, 534u)) != StepResult::MemoryMisaligned ||
        indexed_cpu.gpr[15] != 0xfeedfaceu || indexed_cpu.pc != 0x70u)
        X360_TEST_FAIL();
    indexed_cpu.gpr[3] = 0x100u; indexed_cpu.gpr[4] = 4u; indexed_cpu.pc = 0u;

    if (indexed_cpu.step_detailed(make_indexed(5u, 3u, 4u, 23u)) != StepResult::Executed ||
        indexed_cpu.gpr[5] != 0x89abcdefu || indexed_cpu.gpr[3] != 0x100u ||
        indexed_cpu.pc != 4u) X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(5u, 3u, 4u, 55u)) != StepResult::Executed ||
        indexed_cpu.gpr[5] != 0x89abcdefu || indexed_cpu.gpr[3] != 0x104u ||
        indexed_cpu.pc != 8u) X360_TEST_FAIL();
    indexed_cpu.gpr[3] = 0x100u; indexed_cpu.gpr[4] = 1u;
    if (!indexed_cpu.memory.write8(0x101u, 0x7au)) X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(6u, 3u, 4u, 87u)) != StepResult::Executed ||
        indexed_cpu.gpr[6] != 0x7au || indexed_cpu.gpr[3] != 0x100u) X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(6u, 3u, 4u, 119u)) != StepResult::Executed ||
        indexed_cpu.gpr[6] != 0x7au || indexed_cpu.gpr[3] != 0x101u) X360_TEST_FAIL();
    // Faults and invalid update forms must preserve destination/base/PC.
    indexed_cpu.gpr[3] = 0x100000u; indexed_cpu.gpr[4] = 0u;
    indexed_cpu.gpr[6] = 0x1234u;
    const auto indexed_fault_pc = indexed_cpu.pc;
    if (indexed_cpu.step_detailed(make_indexed(6u, 3u, 4u, 55u)) != StepResult::MemoryOutOfBounds ||
        indexed_cpu.gpr[3] != 0x100000u || indexed_cpu.gpr[6] != 0x1234u ||
        indexed_cpu.pc != indexed_fault_pc) X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(3u, 3u, 4u, 55u)) != StepResult::InvalidForm ||
        indexed_cpu.gpr[3] != 0x100000u || indexed_cpu.pc != indexed_fault_pc) X360_TEST_FAIL();

    // Indexed lhzx/lhzux and lhax/lhaux cover unsigned/signed halfwords.
    indexed_cpu.pc = 0u; indexed_cpu.gpr[3] = 0x130u; indexed_cpu.gpr[4] = 2u;
    if (!indexed_cpu.memory.write16(0x132u, 0x8123u)) X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(9u, 3u, 4u, 279u)) != StepResult::Executed ||
        indexed_cpu.gpr[9] != 0x8123u || indexed_cpu.gpr[3] != 0x130u)
        X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(10u, 3u, 4u, 343u)) != StepResult::Executed ||
        indexed_cpu.gpr[10] != 0xffffffffffff8123ull || indexed_cpu.gpr[3] != 0x130u)
        X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(9u, 3u, 4u, 311u)) != StepResult::Executed ||
        indexed_cpu.gpr[9] != 0x8123u || indexed_cpu.gpr[3] != 0x132u)
        X360_TEST_FAIL();
    indexed_cpu.gpr[3] = 0x130u;
    if (indexed_cpu.step_detailed(make_indexed(10u, 3u, 4u, 375u)) != StepResult::Executed ||
        indexed_cpu.gpr[10] != 0xffffffffffff8123ull || indexed_cpu.gpr[3] != 0x132u)
        X360_TEST_FAIL();
    indexed_cpu.pc = 0x40u; indexed_cpu.gpr[3] = 0x131u; indexed_cpu.gpr[4] = 0u;
    indexed_cpu.gpr[9] = 0x4567u;
    if (indexed_cpu.step_detailed(make_indexed(9u, 3u, 4u, 311u)) != StepResult::MemoryMisaligned ||
        indexed_cpu.gpr[3] != 0x131u || indexed_cpu.gpr[9] != 0x4567u ||
        indexed_cpu.pc != 0x40u) X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(3u, 3u, 4u, 311u)) != StepResult::InvalidForm ||
        indexed_cpu.gpr[3] != 0x131u || indexed_cpu.pc != 0x40u) X360_TEST_FAIL();

    // Indexed lwax/lwaux sign-extend a 32-bit word into the 64-bit GPR.
    indexed_cpu.pc = 0u; indexed_cpu.gpr[3] = 0x150u; indexed_cpu.gpr[4] = 4u;
    if (!indexed_cpu.memory.write32(0x154u, 0x81234567u)) X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(14u, 3u, 4u, 341u)) != StepResult::Executed ||
        indexed_cpu.gpr[14] != 0xffffffff81234567ull || indexed_cpu.gpr[3] != 0x150u)
        X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(14u, 3u, 4u, 373u)) != StepResult::Executed ||
        indexed_cpu.gpr[14] != 0xffffffff81234567ull || indexed_cpu.gpr[3] != 0x154u)
        X360_TEST_FAIL();
    indexed_cpu.pc = 0x44u; indexed_cpu.gpr[3] = 0x151u; indexed_cpu.gpr[4] = 0u;
    indexed_cpu.gpr[14] = 0xfeedfaceu;
    if (indexed_cpu.step_detailed(make_indexed(14u, 3u, 4u, 373u)) != StepResult::MemoryMisaligned ||
        indexed_cpu.gpr[14] != 0xfeedfaceu || indexed_cpu.gpr[3] != 0x151u ||
        indexed_cpu.pc != 0x44u) X360_TEST_FAIL();

    // Indexed stwx/stwux and stbx/stbux store through RA+RB.
    indexed_cpu.pc = 0u; indexed_cpu.gpr[3] = 0x108u; indexed_cpu.gpr[4] = 4u;
    indexed_cpu.gpr[7] = 0x13579bdfu;
    if (indexed_cpu.step_detailed(make_indexed(7u, 3u, 4u, 151u)) != StepResult::Executed ||
        indexed_cpu.gpr[3] != 0x108u || indexed_cpu.pc != 4u) X360_TEST_FAIL();
    std::uint32_t indexed_word = 0u;
    if (!indexed_cpu.memory.read32(0x10cu, indexed_word) ||
        indexed_word != 0x13579bdfu) X360_TEST_FAIL();
    indexed_cpu.pc = 0u; indexed_cpu.gpr[3] = 0x108u;
    if (indexed_cpu.step_detailed(make_indexed(7u, 3u, 4u, 183u)) != StepResult::Executed ||
        indexed_cpu.gpr[3] != 0x10cu || indexed_cpu.pc != 4u) X360_TEST_FAIL();
    indexed_cpu.gpr[3] = 0x120u; indexed_cpu.gpr[4] = 1u;
    indexed_cpu.gpr[8] = 0x123456abu;
    if (indexed_cpu.step_detailed(make_indexed(8u, 3u, 4u, 215u)) != StepResult::Executed)
        X360_TEST_FAIL();
    std::uint8_t indexed_byte = 0u;
    if (!indexed_cpu.memory.read8(0x121u, indexed_byte) || indexed_byte != 0xabu ||
        indexed_cpu.gpr[3] != 0x120u) X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(8u, 3u, 4u, 247u)) != StepResult::Executed ||
        indexed_cpu.gpr[3] != 0x121u) X360_TEST_FAIL();
    // Indexed sthx/sthux write the low halfword in guest big-endian order.
    indexed_cpu.pc = 0u; indexed_cpu.gpr[3] = 0x140u; indexed_cpu.gpr[4] = 2u;
    indexed_cpu.gpr[6] = 0x89abcdefu;
    if (indexed_cpu.step_detailed(make_indexed(6u, 3u, 4u, 407u)) != StepResult::Executed ||
        indexed_cpu.gpr[3] != 0x140u || indexed_cpu.pc != 4u) X360_TEST_FAIL();
    std::uint16_t indexed_half = 0u;
    if (!indexed_cpu.memory.read16(0x142u, indexed_half) || indexed_half != 0xcdefu)
        X360_TEST_FAIL();
    indexed_cpu.gpr[3] = 0x140u; indexed_cpu.pc = 0u;
    if (indexed_cpu.step_detailed(make_indexed(6u, 3u, 4u, 439u)) != StepResult::Executed ||
        indexed_cpu.gpr[3] != 0x142u || indexed_cpu.pc != 4u) X360_TEST_FAIL();
    if (!indexed_cpu.memory.read16(0x142u, indexed_half) || indexed_half != 0xcdefu)
        X360_TEST_FAIL();
    indexed_cpu.pc = 0x84u; indexed_cpu.gpr[3] = 0x141u; indexed_cpu.gpr[4] = 0u;
    if (indexed_cpu.step_detailed(make_indexed(6u, 3u, 4u, 439u)) != StepResult::MemoryMisaligned ||
        indexed_cpu.gpr[3] != 0x141u || indexed_cpu.pc != 0x84u) X360_TEST_FAIL();
    // Indexed doubleword ldx/ldux and stdx/stdux use aligned big-endian 64-bit memory.
    indexed_cpu.pc = 0u; indexed_cpu.gpr[3] = 0x160u; indexed_cpu.gpr[4] = 8u;
    indexed_cpu.gpr[11] = 0x1122334455667788ull;
    if (!indexed_cpu.memory.write64(0x168u, indexed_cpu.gpr[11])) X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(12u, 3u, 4u, 21u)) != StepResult::Executed ||
        indexed_cpu.gpr[12] != 0x1122334455667788ull || indexed_cpu.gpr[3] != 0x160u)
        X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(12u, 3u, 4u, 53u)) != StepResult::Executed ||
        indexed_cpu.gpr[12] != 0x1122334455667788ull || indexed_cpu.gpr[3] != 0x168u)
        X360_TEST_FAIL();
    indexed_cpu.pc = 0u; indexed_cpu.gpr[3] = 0x180u; indexed_cpu.gpr[4] = 8u;
    indexed_cpu.gpr[13] = 0xa1b2c3d4e5f60718ull;
    if (indexed_cpu.step_detailed(make_indexed(13u, 3u, 4u, 149u)) != StepResult::Executed ||
        indexed_cpu.gpr[3] != 0x180u) X360_TEST_FAIL();
    std::uint64_t indexed_double = 0u;
    if (!indexed_cpu.memory.read64(0x188u, indexed_double) ||
        indexed_double != 0xa1b2c3d4e5f60718ull) X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(13u, 3u, 4u, 181u)) != StepResult::Executed ||
        indexed_cpu.gpr[3] != 0x188u) X360_TEST_FAIL();
    indexed_cpu.pc = 0x88u; indexed_cpu.gpr[3] = 0x181u; indexed_cpu.gpr[4] = 0u;
    if (indexed_cpu.step_detailed(make_indexed(12u, 3u, 4u, 53u)) != StepResult::MemoryMisaligned ||
        indexed_cpu.gpr[3] != 0x181u || indexed_cpu.pc != 0x88u) X360_TEST_FAIL();
    // Store faults and illegal update forms leave memory, base and PC unchanged.
    indexed_cpu.pc = 0x80u; indexed_cpu.gpr[3] = 0x100000u;
    indexed_cpu.gpr[4] = 0u; indexed_cpu.gpr[7] = 0xaabbccddu;
    const auto indexed_store_fault_pc = indexed_cpu.pc;
    if (indexed_cpu.step_detailed(make_indexed(7u, 3u, 4u, 183u)) != StepResult::MemoryOutOfBounds ||
        indexed_cpu.gpr[3] != 0x100000u || indexed_cpu.pc != indexed_store_fault_pc)
        X360_TEST_FAIL();
    if (indexed_cpu.step_detailed(make_indexed(3u, 3u, 4u, 183u)) != StepResult::InvalidForm ||
        indexed_cpu.gpr[3] != 0x100000u || indexed_cpu.pc != indexed_store_fault_pc)
        X360_TEST_FAIL();
    indexed_cpu.gpr[3] = 0u; indexed_cpu.gpr[4] = 4u;
    if (indexed_cpu.step_detailed(make_indexed(7u, 0u, 4u, 183u)) != StepResult::InvalidForm ||
        indexed_cpu.pc != indexed_store_fault_pc) X360_TEST_FAIL();

    PpcCpu fetch_cpu;
    const std::uint32_t addi_r3_42 = (14u << 26u) | (3u << 21u) | 42u;
    if (!fetch_cpu.memory.write32(0u, addi_r3_42) ||
        fetch_cpu.step_from_memory() != StepResult::Executed ||
        fetch_cpu.gpr[3] != 42u || fetch_cpu.pc != 4u) X360_TEST_FAIL();
    const std::uint32_t addi_r4_r3_minus1 = (14u << 26u) | (4u << 21u) | (3u << 16u) | 0xffffu;
    if (!fetch_cpu.memory.write32(4u, addi_r4_r3_minus1) ||
        fetch_cpu.step_from_memory() != StepResult::Executed ||
        fetch_cpu.gpr[4] != 41u || fetch_cpu.pc != 8u) X360_TEST_FAIL();
    if (!fetch_cpu.memory.write32(8u, 0u) ||
        fetch_cpu.step_from_memory() != StepResult::InvalidInstruction ||
        fetch_cpu.pc != 8u) X360_TEST_FAIL();
    PpcCpu run_cpu;
    const std::uint32_t run_addi_r3_5 = (14u << 26u) | (3u << 21u) | 5u;
    const std::uint32_t run_addi_r4_r3_7 = (14u << 26u) | (4u << 21u) | (3u << 16u) | 7u;
    if (!run_cpu.memory.write32(0u, run_addi_r3_5) ||
        !run_cpu.memory.write32(4u, run_addi_r4_r3_7)) X360_TEST_FAIL();
    std::size_t executed_steps = 99u;
    if (run_cpu.run_steps(1u, executed_steps) != StepResult::Executed ||
        executed_steps != 1u || run_cpu.gpr[3] != 5u ||
        run_cpu.gpr[4] != 0u || run_cpu.pc != 4u) X360_TEST_FAIL();
    if (run_cpu.run_steps(4u, executed_steps) != StepResult::InvalidInstruction ||
        executed_steps != 1u || run_cpu.gpr[4] != 12u ||
        run_cpu.pc != 8u) X360_TEST_FAIL();
    if (run_cpu.run_steps(0u, executed_steps) != StepResult::Executed ||
        executed_steps != 0u || run_cpu.pc != 8u) X360_TEST_FAIL();

    // A self-branch with LK exercises the run budget without allowing an infinite loop.
    PpcCpu branch_budget_cpu;
    const std::uint32_t branch_to_self_link = (18u << 26u) | 1u;
    if (!branch_budget_cpu.memory.write32(0u, branch_to_self_link)) X360_TEST_FAIL();
    if (branch_budget_cpu.run_steps(5u, executed_steps) != StepResult::Executed ||
        executed_steps != 5u || branch_budget_cpu.pc != 0u ||
        branch_budget_cpu.lr != 4u) X360_TEST_FAIL();

    // Relative negative displacement branches back to the start and links next PC.
    PpcCpu backward_branch_cpu;
    backward_branch_cpu.pc = 8u;
    const std::uint32_t branch_back_link = (18u << 26u) | 0x03fffff8u | 1u;
    if (backward_branch_cpu.step_detailed(branch_back_link) != StepResult::Executed ||
        backward_branch_cpu.pc != 0u || backward_branch_cpu.lr != 12u)
        X360_TEST_FAIL();
    // Absolute branch sign-extends its 26-bit displacement rather than using CIA.
    PpcCpu absolute_branch_cpu;
    const std::uint32_t branch_absolute_negative = (18u << 26u) | 0x03fffffcu | 2u;
    if (absolute_branch_cpu.step_detailed(branch_absolute_negative) != StepResult::Executed ||
        absolute_branch_cpu.pc != 0xfffffffffffffffcull)
        X360_TEST_FAIL();

    fetch_cpu.pc = 2u;
    if (fetch_cpu.step_from_memory() != StepResult::MemoryMisaligned ||
        fetch_cpu.pc != 2u) X360_TEST_FAIL();
    fetch_cpu.pc = 0x00100000u;
    if (fetch_cpu.step_from_memory() != StepResult::MemoryOutOfBounds ||
        fetch_cpu.pc != 0x00100000u) X360_TEST_FAIL();
    fetch_cpu.pc = 0x100000000ull;
    if (fetch_cpu.step_from_memory() != StepResult::MemoryOutOfBounds ||
        fetch_cpu.pc != 0x100000000ull) X360_TEST_FAIL();

    const std::array<std::uint8_t, 4> bytes{{0x38, 0x60, 0x00, 0x2a}};
    if (PpcCpu::decode_big_endian(bytes) != ((14u << 26u) | (3u << 21u) | 42u)) X360_TEST_FAIL();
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
        info.optional_headers.size() != 2u) X360_TEST_FAIL();
    bytes[0]='N';
    return !inspect_xex2_header(bytes, info);
}
}
