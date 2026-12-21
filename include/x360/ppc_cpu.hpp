#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace x360 {

enum class MemoryAccessResult { Success, OutOfBounds, Misaligned };
enum class StepResult { Executed, InvalidInstruction, InvalidForm, MemoryOutOfBounds, MemoryMisaligned };

// Bounded big-endian guest RAM model for isolated CPU experiments.
class GuestMemory {
public:
    explicit GuestMemory(std::size_t size = 1024u * 1024u);

    bool read8(std::uint32_t address, std::uint8_t& value) const;
    MemoryAccessResult read8_checked(std::uint32_t address, std::uint8_t& value) const;
    bool read16(std::uint32_t address, std::uint16_t& value) const;
    bool read32(std::uint32_t address, std::uint32_t& value) const;
    bool read64(std::uint32_t address, std::uint64_t& value) const;
    MemoryAccessResult read16_checked(std::uint32_t address, std::uint16_t& value) const;
    MemoryAccessResult read32_checked(std::uint32_t address, std::uint32_t& value) const;
    MemoryAccessResult read64_checked(std::uint32_t address, std::uint64_t& value) const;
    bool write8(std::uint32_t address, std::uint8_t value);
    MemoryAccessResult write8_checked(std::uint32_t address, std::uint8_t value);
    bool write16(std::uint32_t address, std::uint16_t value);
    bool write32(std::uint32_t address, std::uint32_t value);
    bool write64(std::uint32_t address, std::uint64_t value);
    MemoryAccessResult write16_checked(std::uint32_t address, std::uint16_t value);
    MemoryAccessResult write32_checked(std::uint32_t address, std::uint32_t value);
    MemoryAccessResult write64_checked(std::uint32_t address, std::uint64_t value);
    std::size_t size() const noexcept { return bytes_.size(); }

private:
    std::vector<std::uint8_t> bytes_;
};

// First-stage bus boundary: currently maps the guest RAM window at address zero.
// Device/MMIO regions can be added here without changing CPU instruction handlers.
class GuestBus {
public:
    explicit GuestBus(GuestMemory& ram, std::uint32_t ram_base = 0u) noexcept
        : ram_(&ram), ram_base_(ram_base) {}

    MemoryAccessResult read8(std::uint32_t address, std::uint8_t& value) const;
    MemoryAccessResult read16(std::uint32_t address, std::uint16_t& value) const;
    MemoryAccessResult read32(std::uint32_t address, std::uint32_t& value) const;
    MemoryAccessResult read64(std::uint32_t address, std::uint64_t& value) const;
    MemoryAccessResult write8(std::uint32_t address, std::uint8_t value);
    MemoryAccessResult write16(std::uint32_t address, std::uint16_t value);
    MemoryAccessResult write32(std::uint32_t address, std::uint32_t value);
    MemoryAccessResult write64(std::uint32_t address, std::uint64_t value);

private:
    bool translate(std::uint32_t address, std::size_t width, std::uint32_t& offset) const noexcept;
    GuestMemory* ram_;
    std::uint32_t ram_base_;
};

// Clean-room PowerPC subset only; not a Xenon implementation or XEX loader.
class PpcCpu {
public:
    std::array<std::uint64_t, 32> gpr{};
    std::uint64_t pc = 0;
    std::uint64_t lr = 0;
    std::uint64_t ctr = 0;
    std::uint32_t cr = 0;
    std::uint32_t xer = 0; // SO, OV and CA occupy bits 31, 30 and 29.
    GuestMemory memory{};
    GuestBus bus{memory};

    // GuestBus holds a non-owning pointer to this object's memory member.
    // Prevent implicit copies/moves from leaving that pointer bound to another CPU.
    PpcCpu() = default;
    PpcCpu(const PpcCpu&) = delete;
    PpcCpu& operator=(const PpcCpu&) = delete;
    PpcCpu(PpcCpu&&) = delete;
    PpcCpu& operator=(PpcCpu&&) = delete;

    StepResult step_detailed(std::uint32_t instruction);
    // Fetch one big-endian instruction at PC from guest RAM, then execute it.
    StepResult step_from_memory();
    // Execute at most max_steps sequential guest instructions; stop on first fault.
    StepResult run_steps(std::size_t max_steps, std::size_t& executed_steps);
    bool step(std::uint32_t instruction) { return step_detailed(instruction) == StepResult::Executed; }
    static std::uint32_t decode_big_endian(const std::array<std::uint8_t, 4>& bytes);
};

} // namespace x360
