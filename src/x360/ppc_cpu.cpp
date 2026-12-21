#include "x360/ppc_cpu.hpp"

namespace x360 {
namespace {
std::int64_t sign_extend(std::uint32_t value, unsigned bits) {
    const std::uint32_t sign = 1u << (bits - 1u);
    if ((value & sign) != 0u)
        return static_cast<std::int64_t>(value) - (std::int64_t{1} << bits);
    return static_cast<std::int64_t>(value);
}

constexpr std::uint32_t XER_SO = 0x80000000u;
constexpr std::uint32_t XER_OV = 0x40000000u;

std::uint32_t cr_field(unsigned field, bool less, bool greater, bool equal, bool so) {
    const unsigned shift = 28u - field * 4u;
    const std::uint32_t nibble = (less ? 8u : 0u) |
                                 (greater ? 4u : 0u) |
                                 (equal ? 2u : 0u) |
                                 (so ? 1u : 0u);
    return nibble << shift;
}

void set_cr_field(std::uint32_t& cr, unsigned field,
                  bool less, bool greater, bool equal, bool so = false) {
    if (field > 7u) return;
    const unsigned shift = 28u - field * 4u;
    cr = (cr & ~(0xfu << shift)) | cr_field(field, less, greater, equal, so);
}

void set_cr0_from_signed(std::uint32_t& cr, std::uint64_t value, bool so) {
    const auto signed_value = static_cast<std::int64_t>(value);
    set_cr_field(cr, 0u, signed_value < 0, signed_value > 0, signed_value == 0, so);
}

void set_cr0_from_unsigned(std::uint32_t& cr, std::uint64_t value, bool so) {
    set_cr_field(cr, 0u, false, value != 0, value == 0, so);
}
}

GuestMemory::GuestMemory(std::size_t size) : bytes_(size, 0) {}

MemoryAccessResult GuestMemory::read8_checked(std::uint32_t address, std::uint8_t& value) const {
    if (address >= bytes_.size()) return MemoryAccessResult::OutOfBounds;
    value = bytes_[address];
    return MemoryAccessResult::Success;
}

bool GuestMemory::read8(std::uint32_t address, std::uint8_t& value) const {
    return read8_checked(address, value) == MemoryAccessResult::Success;
}

MemoryAccessResult GuestMemory::read16_checked(std::uint32_t address, std::uint16_t& value) const {
    if ((address & 1u) != 0u) return MemoryAccessResult::Misaligned;
    if (address > bytes_.size() || bytes_.size() - address < 2u)
        return MemoryAccessResult::OutOfBounds;
    value = static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(bytes_[address]) << 8u) |
        static_cast<std::uint16_t>(bytes_[address + 1u]));
    return MemoryAccessResult::Success;
}

bool GuestMemory::read16(std::uint32_t address, std::uint16_t& value) const {
    return read16_checked(address, value) == MemoryAccessResult::Success;
}

MemoryAccessResult GuestMemory::read32_checked(std::uint32_t address, std::uint32_t& value) const {
    if ((address & 3u) != 0u) return MemoryAccessResult::Misaligned;
    if (address > bytes_.size() || bytes_.size() - address < 4u)
        return MemoryAccessResult::OutOfBounds;
    value = (static_cast<std::uint32_t>(bytes_[address]) << 24u) |
            (static_cast<std::uint32_t>(bytes_[address + 1u]) << 16u) |
            (static_cast<std::uint32_t>(bytes_[address + 2u]) << 8u) |
            static_cast<std::uint32_t>(bytes_[address + 3u]);
    return MemoryAccessResult::Success;
}

bool GuestMemory::read32(std::uint32_t address, std::uint32_t& value) const {
    return read32_checked(address, value) == MemoryAccessResult::Success;
}

MemoryAccessResult GuestMemory::read64_checked(std::uint32_t address, std::uint64_t& value) const {
    if ((address & 7u) != 0u) return MemoryAccessResult::Misaligned;
    if (address > bytes_.size() || bytes_.size() - address < 8u)
        return MemoryAccessResult::OutOfBounds;
    value = 0u;
    for (unsigned i = 0u; i < 8u; ++i)
        value = (value << 8u) | bytes_[address + i];
    return MemoryAccessResult::Success;
}

bool GuestMemory::read64(std::uint32_t address, std::uint64_t& value) const {
    return read64_checked(address, value) == MemoryAccessResult::Success;
}

MemoryAccessResult GuestMemory::write8_checked(std::uint32_t address, std::uint8_t value) {
    if (address >= bytes_.size()) return MemoryAccessResult::OutOfBounds;
    bytes_[address] = value;
    return MemoryAccessResult::Success;
}

bool GuestMemory::write8(std::uint32_t address, std::uint8_t value) {
    return write8_checked(address, value) == MemoryAccessResult::Success;
}

MemoryAccessResult GuestMemory::write16_checked(std::uint32_t address, std::uint16_t value) {
    if ((address & 1u) != 0u) return MemoryAccessResult::Misaligned;
    if (address > bytes_.size() || bytes_.size() - address < 2u)
        return MemoryAccessResult::OutOfBounds;
    bytes_[address] = static_cast<std::uint8_t>(value >> 8u);
    bytes_[address + 1u] = static_cast<std::uint8_t>(value);
    return MemoryAccessResult::Success;
}

bool GuestMemory::write16(std::uint32_t address, std::uint16_t value) {
    return write16_checked(address, value) == MemoryAccessResult::Success;
}

MemoryAccessResult GuestMemory::write32_checked(std::uint32_t address, std::uint32_t value) {
    if ((address & 3u) != 0u) return MemoryAccessResult::Misaligned;
    if (address > bytes_.size() || bytes_.size() - address < 4u)
        return MemoryAccessResult::OutOfBounds;
    bytes_[address] = static_cast<std::uint8_t>(value >> 24u);
    bytes_[address + 1u] = static_cast<std::uint8_t>(value >> 16u);
    bytes_[address + 2u] = static_cast<std::uint8_t>(value >> 8u);
    bytes_[address + 3u] = static_cast<std::uint8_t>(value);
    return MemoryAccessResult::Success;
}

bool GuestMemory::write32(std::uint32_t address, std::uint32_t value) {
    return write32_checked(address, value) == MemoryAccessResult::Success;
}

MemoryAccessResult GuestMemory::write64_checked(std::uint32_t address, std::uint64_t value) {
    if ((address & 7u) != 0u) return MemoryAccessResult::Misaligned;
    if (address > bytes_.size() || bytes_.size() - address < 8u)
        return MemoryAccessResult::OutOfBounds;
    for (unsigned i = 0u; i < 8u; ++i)
        bytes_[address + i] = static_cast<std::uint8_t>(value >> (56u - i * 8u));
    return MemoryAccessResult::Success;
}

bool GuestMemory::write64(std::uint32_t address, std::uint64_t value) {
    return write64_checked(address, value) == MemoryAccessResult::Success;
}

bool GuestBus::translate(std::uint32_t address, std::size_t width,
                          std::uint32_t& offset) const noexcept {
    if (address < ram_base_ || width == 0u) return false;
    // A 32-bit guest access must not wrap past the end of its address space.
    const std::uint64_t last_address = static_cast<std::uint64_t>(address) +
                                       static_cast<std::uint64_t>(width) - 1u;
    if (last_address > UINT32_MAX) return false;
    offset = address - ram_base_;
    return static_cast<std::size_t>(offset) < ram_->size();
}

MemoryAccessResult GuestBus::read8(std::uint32_t a, std::uint8_t& v) const {
    std::uint32_t o = 0u;
    return translate(a, 1u, o) ? ram_->read8_checked(o, v) : MemoryAccessResult::OutOfBounds;
}
MemoryAccessResult GuestBus::read16(std::uint32_t a, std::uint16_t& v) const {
    std::uint32_t o = 0u;
    return translate(a, 2u, o) ? ram_->read16_checked(o, v) : MemoryAccessResult::OutOfBounds;
}
MemoryAccessResult GuestBus::read32(std::uint32_t a, std::uint32_t& v) const {
    std::uint32_t o = 0u;
    return translate(a, 4u, o) ? ram_->read32_checked(o, v) : MemoryAccessResult::OutOfBounds;
}
MemoryAccessResult GuestBus::read64(std::uint32_t a, std::uint64_t& v) const {
    std::uint32_t o = 0u;
    return translate(a, 8u, o) ? ram_->read64_checked(o, v) : MemoryAccessResult::OutOfBounds;
}
MemoryAccessResult GuestBus::write8(std::uint32_t a, std::uint8_t v) {
    std::uint32_t o = 0u;
    return translate(a, 1u, o) ? ram_->write8_checked(o, v) : MemoryAccessResult::OutOfBounds;
}
MemoryAccessResult GuestBus::write16(std::uint32_t a, std::uint16_t v) {
    std::uint32_t o = 0u;
    return translate(a, 2u, o) ? ram_->write16_checked(o, v) : MemoryAccessResult::OutOfBounds;
}
MemoryAccessResult GuestBus::write32(std::uint32_t a, std::uint32_t v) {
    std::uint32_t o = 0u;
    return translate(a, 4u, o) ? ram_->write32_checked(o, v) : MemoryAccessResult::OutOfBounds;
}
MemoryAccessResult GuestBus::write64(std::uint32_t a, std::uint64_t v) {
    std::uint32_t o = 0u;
    return translate(a, 8u, o) ? ram_->write64_checked(o, v) : MemoryAccessResult::OutOfBounds;
}

StepResult PpcCpu::step_detailed(std::uint32_t instruction) {
    const std::uint32_t opcode = instruction >> 26u;
    const unsigned rt_rs = (instruction >> 21u) & 31u;
    const unsigned ra = (instruction >> 16u) & 31u;
    const std::uint16_t immediate = static_cast<std::uint16_t>(instruction);
    const std::uint64_t base = ra == 0 ? 0 : gpr[ra];
    const std::uint64_t next_pc = pc + 4u;
    const auto resolve_guest_address = [](std::uint64_t base_address,
                                          std::int16_t displacement,
                                          std::uint32_t& address) {
        std::uint64_t effective = 0;
        if (displacement >= 0) {
            const auto offset = static_cast<std::uint64_t>(displacement);
            if (base_address > UINT64_MAX - offset) return false;
            effective = base_address + offset;
        } else {
            const auto offset = static_cast<std::uint64_t>(
                -static_cast<std::int32_t>(displacement));
            if (base_address < offset) return false;
            effective = base_address - offset;
        }
        if (effective > UINT32_MAX) return false;
        address = static_cast<std::uint32_t>(effective);
        return true;
    };

    if (opcode == 19u) { // selected XL-form condition-register and branch instructions
        const unsigned xo = (instruction >> 1u) & 0x3ffu;
        if (xo == 150u) { // isync: instruction-stream synchronization barrier
            if ((instruction & 0x03fff801u) != 0u)
                return StepResult::InvalidForm;
            // The current interpreter executes one guest instruction at a time.
            // A future translated/block or multicore backend must enforce the barrier.
            pc = next_pc;
            return StepResult::Executed;
        }
        if (xo == 33u || xo == 129u || xo == 193u || xo == 225u ||
            xo == 257u || xo == 289u || xo == 417u || xo == 449u) {
            // CR logical instructions: crnor, crandc, crxor, crnand,
            // crand, creqv, crorc and cror.
            if ((instruction & 1u) != 0u) return StepResult::InvalidForm;
            const unsigned bt = (instruction >> 21u) & 31u;
            const unsigned ba = (instruction >> 16u) & 31u;
            const unsigned bb = (instruction >> 11u) & 31u;
            const std::uint32_t bt_mask = std::uint32_t{1} << (31u - bt);
            const bool a = ((cr >> (31u - ba)) & 1u) != 0u;
            const bool b = ((cr >> (31u - bb)) & 1u) != 0u;
            bool value = false;
            switch (xo) {
            case 33u: value = !(a || b); break;       // crnor
            case 129u: value = a && !b; break;        // crandc
            case 193u: value = a != b; break;         // crxor
            case 225u: value = !(a && b); break;      // crnand
            case 257u: value = a && b; break;         // crand
            case 289u: value = a == b; break;         // creqv
            case 417u: value = a || !b; break;        // crorc
            case 449u: value = a || b; break;         // cror
            default: return StepResult::InvalidInstruction;
            }
            if (value) cr |= bt_mask;
            else cr &= ~bt_mask;
            pc = next_pc;
            return StepResult::Executed;
        }
        if (xo == 0u) { // mcrf: copy one CR field to another
            if ((instruction & 0x0003f801u) != 0u)
                return StepResult::InvalidForm;
            const unsigned bf = (instruction >> 23u) & 7u;
            const unsigned bfa = (instruction >> 18u) & 7u;
            const unsigned source_shift = 28u - bfa * 4u;
            const unsigned target_shift = 28u - bf * 4u;
            const std::uint32_t nibble = (cr >> source_shift) & 0xfu;
            cr = (cr & ~(0xfu << target_shift)) | (nibble << target_shift);
            pc = next_pc;
            return StepResult::Executed;
        }
        if (xo != 16u && xo != 528u) return StepResult::InvalidInstruction; // bclr / bcctr subset
        // XL-form branch bits 13-15 are reserved; BH occupies bits 11-12.
        if ((instruction & 0x0000e000u) != 0u) return StepResult::InvalidForm;
        const unsigned bo = (instruction >> 21u) & 31u;
        // bcctr cannot decrement/test CTR because CTR supplies the target.
        if (xo == 528u && (bo & 0x04u) == 0u) return StepResult::InvalidForm;
        const unsigned bi = (instruction >> 16u) & 31u;
        bool ctr_ok = true;
        if ((bo & 0x04u) == 0u) {
            --ctr;
            const bool ctr_nonzero = ctr != 0u;
            ctr_ok = ctr_nonzero != ((bo & 0x02u) != 0u);
        }
        bool condition_ok = true;
        if ((bo & 0x10u) == 0u) {
            const bool cr_bit = ((cr >> (31u - bi)) & 1u) != 0u;
            condition_ok = cr_bit == ((bo & 0x08u) != 0u);
        }
        const std::uint64_t target = (xo == 16u ? lr : ctr) & ~std::uint64_t{3};
        if ((instruction & 1u) != 0u) lr = next_pc;
        pc = (ctr_ok && condition_ok) ? target : next_pc;
        return StepResult::Executed;
    }

    if (opcode == 31u) { // selected X-form integer operations and compares
        const unsigned xo = (instruction >> 1u) & 0x3ffu;
        const unsigned rb = (instruction >> 11u) & 31u;
        if (xo == 598u) { // sync family: L=0 sync, L=1 lwsync, L=2 ptesync
            const unsigned level = (instruction >> 21u) & 3u;
            if (level == 3u || (instruction & 0x039ff801u) != 0u)
                return StepResult::InvalidForm;
            // The interpreter is currently single-threaded and executes each
            // instruction in order. A threaded/JIT backend must enforce this barrier.
            pc = next_pc;
            return StepResult::Executed;
        }
        if (xo == 854u) { // eieio: enforce ordering of device I/O accesses
            if ((instruction & 0x03fff801u) != 0u)
                return StepResult::InvalidForm;
            // Device/MMIO ordering becomes observable when the bus is implemented.
            pc = next_pc;
            return StepResult::Executed;
        }
        // Byte-reversed indexed loads/stores. These access normal aligned
        // guest memory but reverse byte order within the transferred element.
        if (xo == 532u || xo == 534u || xo == 790u ||
            xo == 660u || xo == 662u || xo == 918u) {
            const bool store = xo == 660u || xo == 662u || xo == 918u;
            const unsigned width = (xo == 532u || xo == 660u) ? 8u
                                 : (xo == 534u || xo == 662u) ? 4u : 2u;
            const std::uint64_t base_address = ra == 0u ? 0u : gpr[ra];
            if (base_address > UINT64_MAX - gpr[rb]) return StepResult::MemoryOutOfBounds;
            const std::uint64_t effective = base_address + gpr[rb];
            if (effective > UINT32_MAX) return StepResult::MemoryOutOfBounds;
            const auto address = static_cast<std::uint32_t>(effective);
            MemoryAccessResult access = MemoryAccessResult::Success;
            std::uint64_t value = 0u;
            if (store) {
                value = gpr[rt_rs];
                for (unsigned i = 0u; i < width / 2u; ++i) {
                    const unsigned shift = i * 8u;
                    const unsigned opposite = (width - 1u - i) * 8u;
                    const std::uint64_t a = (value >> shift) & 0xffu;
                    const std::uint64_t b = (value >> opposite) & 0xffu;
                    value &= ~(std::uint64_t{0xff} << shift);
                    value &= ~(std::uint64_t{0xff} << opposite);
                    value |= a << opposite;
                    value |= b << shift;
                }
                if (width == 8u) access = bus.write64(address, value);
                else if (width == 4u) access = bus.write32(address, static_cast<std::uint32_t>(value));
                else access = bus.write16(address, static_cast<std::uint16_t>(value));
            } else {
                if (width == 8u) access = bus.read64(address, value);
                else if (width == 4u) {
                    std::uint32_t word = 0u;
                    access = bus.read32(address, word);
                    value = word;
                } else {
                    std::uint16_t half = 0u;
                    access = bus.read16(address, half);
                    value = half;
                }
                if (access == MemoryAccessResult::Success) {
                    std::uint64_t reversed = 0u;
                    for (unsigned i = 0u; i < width; ++i)
                        reversed = (reversed << 8u) | ((value >> (i * 8u)) & 0xffu);
                    value = reversed;
                }
            }
            if (access != MemoryAccessResult::Success)
                return access == MemoryAccessResult::Misaligned
                    ? StepResult::MemoryMisaligned : StepResult::MemoryOutOfBounds;
            if (!store) gpr[rt_rs] = value;
            pc = next_pc;
            return StepResult::Executed;
        }
        // Indexed byte/word loads. Effective addresses are computed from RA+RB;
        // update forms commit RA only after a successful memory access.
        if (xo == 23u || xo == 55u || xo == 87u || xo == 119u ||
            xo == 279u || xo == 311u || xo == 343u || xo == 375u ||
            xo == 341u || xo == 373u) {
            const bool update = xo == 55u || xo == 119u || xo == 311u ||
                                xo == 375u || xo == 373u;
            const bool byte_access = xo == 87u || xo == 119u;
            const bool half_access = xo == 279u || xo == 311u || xo == 343u || xo == 375u;
            const bool signed_half = xo == 343u || xo == 375u;
            const bool signed_word = xo == 341u || xo == 373u;
            if (update && (ra == 0u || rt_rs == ra)) return StepResult::InvalidForm;
            const std::uint64_t base_address = ra == 0u ? 0u : gpr[ra];
            if (base_address > UINT64_MAX - gpr[rb]) return StepResult::MemoryOutOfBounds;
            const std::uint64_t effective = base_address + gpr[rb];
            if (effective > UINT32_MAX) return StepResult::MemoryOutOfBounds;
            const auto address = static_cast<std::uint32_t>(effective);
            if (byte_access) {
                std::uint8_t value = 0u;
                const auto access = bus.read8(address, value);
                if (access != MemoryAccessResult::Success)
                    return StepResult::MemoryOutOfBounds;
                gpr[rt_rs] = value;
            } else if (half_access) {
                std::uint16_t value = 0u;
                const auto access = bus.read16(address, value);
                if (access != MemoryAccessResult::Success)
                    return access == MemoryAccessResult::Misaligned
                        ? StepResult::MemoryMisaligned : StepResult::MemoryOutOfBounds;
                gpr[rt_rs] = signed_half
                    ? static_cast<std::uint64_t>(static_cast<std::int64_t>(
                          static_cast<std::int16_t>(value)))
                    : static_cast<std::uint64_t>(value);
            } else {
                std::uint32_t value = 0u;
                const auto access = bus.read32(address, value);
                if (access != MemoryAccessResult::Success)
                    return access == MemoryAccessResult::Misaligned
                        ? StepResult::MemoryMisaligned : StepResult::MemoryOutOfBounds;
                gpr[rt_rs] = signed_word
                    ? static_cast<std::uint64_t>(static_cast<std::int64_t>(
                          static_cast<std::int32_t>(value)))
                    : static_cast<std::uint64_t>(value);
            }
            if (update) gpr[ra] = effective;
            pc = next_pc;
            return StepResult::Executed;
        }
        // Indexed byte/word stores. Update forms commit RA only after a successful write.
        if (xo == 151u || xo == 183u || xo == 215u || xo == 247u ||
            xo == 407u || xo == 439u) {
            const bool update = xo == 183u || xo == 247u || xo == 439u;
            const bool byte_access = xo == 215u || xo == 247u;
            const bool half_access = xo == 407u || xo == 439u;
            if (update && (ra == 0u || rt_rs == ra)) return StepResult::InvalidForm;
            const std::uint64_t base_address = ra == 0u ? 0u : gpr[ra];
            if (base_address > UINT64_MAX - gpr[rb]) return StepResult::MemoryOutOfBounds;
            const std::uint64_t effective = base_address + gpr[rb];
            if (effective > UINT32_MAX) return StepResult::MemoryOutOfBounds;
            const auto address = static_cast<std::uint32_t>(effective);
            MemoryAccessResult access = MemoryAccessResult::Success;
            if (byte_access) {
                access = bus.write8(address, static_cast<std::uint8_t>(gpr[rt_rs]));
            } else if (half_access) {
                access = bus.write16(address, static_cast<std::uint16_t>(gpr[rt_rs]));
            } else {
                access = bus.write32(address, static_cast<std::uint32_t>(gpr[rt_rs]));
            }
            if (access != MemoryAccessResult::Success)
                return access == MemoryAccessResult::Misaligned
                    ? StepResult::MemoryMisaligned : StepResult::MemoryOutOfBounds;
            if (update) gpr[ra] = effective;
            pc = next_pc;
            return StepResult::Executed;
        }
        // Indexed doubleword loads (ldx/ldux).
        if (xo == 21u || xo == 53u) {
            const bool update = xo == 53u;
            if (update && (ra == 0u || rt_rs == ra)) return StepResult::InvalidForm;
            const std::uint64_t base_address = ra == 0u ? 0u : gpr[ra];
            if (base_address > UINT64_MAX - gpr[rb]) return StepResult::MemoryOutOfBounds;
            const std::uint64_t effective = base_address + gpr[rb];
            if (effective > UINT32_MAX) return StepResult::MemoryOutOfBounds;
            std::uint64_t value = 0u;
            const auto access = bus.read64(static_cast<std::uint32_t>(effective), value);
            if (access != MemoryAccessResult::Success)
                return access == MemoryAccessResult::Misaligned
                    ? StepResult::MemoryMisaligned : StepResult::MemoryOutOfBounds;
            gpr[rt_rs] = value;
            if (update) gpr[ra] = effective;
            pc = next_pc;
            return StepResult::Executed;
        }
        // Indexed doubleword stores (stdx/stdux).
        if (xo == 149u || xo == 181u) {
            const bool update = xo == 181u;
            if (update && (ra == 0u || rt_rs == ra)) return StepResult::InvalidForm;
            const std::uint64_t base_address = ra == 0u ? 0u : gpr[ra];
            if (base_address > UINT64_MAX - gpr[rb]) return StepResult::MemoryOutOfBounds;
            const std::uint64_t effective = base_address + gpr[rb];
            if (effective > UINT32_MAX) return StepResult::MemoryOutOfBounds;
            const auto access = bus.write64(static_cast<std::uint32_t>(effective), gpr[rt_rs]);
            if (access != MemoryAccessResult::Success)
                return access == MemoryAccessResult::Misaligned
                    ? StepResult::MemoryMisaligned : StepResult::MemoryOutOfBounds;
            if (update) gpr[ra] = effective;
            pc = next_pc;
            return StepResult::Executed;
        }
        // isel uses a five-bit XO plus a CR-bit selector in bits 6-10.
        if (((instruction >> 1u) & 0x1fu) == 15u) {
            if ((instruction & 1u) != 0u) return StepResult::InvalidForm;
            const unsigned rb_index = (instruction >> 11u) & 31u;
            const unsigned condition_bit = (instruction >> 6u) & 31u;
            const bool condition = ((cr >> (31u - condition_bit)) & 1u) != 0u;
            gpr[rt_rs] = condition ? gpr[ra] : gpr[rb_index];
            pc = next_pc;
            return StepResult::Executed;
        }
        if (xo == 0u || xo == 32u) { // cmp / cmpl
            // Bit 22 is reserved in the compare X-form encoding.
            if ((instruction & (1u << 22u)) != 0u) return StepResult::InvalidForm;
            const unsigned field = (instruction >> 23u) & 7u;
            const bool is_64 = (instruction & (1u << 21u)) != 0u;
            if (xo == 0u) {
                const std::int64_t lhs = is_64
                    ? static_cast<std::int64_t>(gpr[ra])
                    : static_cast<std::int32_t>(gpr[ra] & 0xffffffffu);
                const std::int64_t rhs = is_64
                    ? static_cast<std::int64_t>(gpr[(instruction >> 11u) & 31u])
                    : static_cast<std::int32_t>(gpr[(instruction >> 11u) & 31u] & 0xffffffffu);
                set_cr_field(cr, field, lhs < rhs, lhs > rhs, lhs == rhs, (xer & XER_SO) != 0u);
            } else {
                const std::uint64_t lhs = is_64 ? gpr[ra]
                    : static_cast<std::uint32_t>(gpr[ra]);
                const std::uint64_t rhs = is_64 ? gpr[(instruction >> 11u) & 31u]
                    : static_cast<std::uint32_t>(gpr[(instruction >> 11u) & 31u]);
                set_cr_field(cr, field, lhs < rhs, lhs > rhs, lhs == rhs);
            }
            pc = next_pc;
            return StepResult::Executed;
        }
        if (xo == 512u) { // mcrxr: move XER SO/OV/CA to a CR field and clear them
            if ((instruction & 0x007ff801u) != 0u)
                return StepResult::InvalidForm;
            const unsigned field = (instruction >> 23u) & 7u;
            const bool so = (xer & XER_SO) != 0u;
            const bool ov = (xer & XER_OV) != 0u;
            const bool ca = (xer & 0x20000000u) != 0u;
            set_cr_field(cr, field, so, ov, ca, false);
            xer &= ~0xe0000000u;
            pc = next_pc;
            return StepResult::Executed;
        }
        if (xo == 19u) { // mfcr: move condition register to GPR
            if ((instruction & 0x001ff800u) != 0u)
                return StepResult::InvalidForm;
            gpr[rt_rs] = cr;
            pc = next_pc;
            return StepResult::Executed;
        }
        if (xo == 144u) { // mtcrf: move selected GPR nibbles into CR fields
            if ((instruction & 0x00100001u) != 0u)
                return StepResult::InvalidForm; // W and Rc are not implemented
            const unsigned field_mask = (instruction >> 12u) & 0xffu;
            const std::uint32_t source = static_cast<std::uint32_t>(gpr[rt_rs]);
            for (unsigned field = 0u; field < 8u; ++field) {
                if ((field_mask & (1u << (7u - field))) == 0u) continue;
                const unsigned shift = 28u - field * 4u;
                const std::uint32_t mask = 0xfu << shift;
                cr = (cr & ~mask) | (source & mask);
            }
            pc = next_pc;
            return StepResult::Executed;
        }
        if (xo == 339u || xo == 467u) { // mfspr / mtspr for XER, LR, CTR
            if ((instruction & 1u) != 0u) return StepResult::InvalidForm;
            const unsigned spr = (((instruction >> 11u) & 31u) << 5u) |
                                 ((instruction >> 16u) & 31u);
            if (spr != 1u && spr != 8u && spr != 9u)
                return StepResult::InvalidInstruction;
            if (xo == 339u) {
                if (spr == 1u) gpr[rt_rs] = xer;
                else if (spr == 8u) gpr[rt_rs] = lr;
                else gpr[rt_rs] = ctr;
            } else {
                if (spr == 1u) xer = static_cast<std::uint32_t>(gpr[rt_rs]);
                else if (spr == 8u) lr = gpr[rt_rs];
                else ctr = gpr[rt_rs];
            }
            pc = next_pc;
            return StepResult::Executed;
        }
        const bool record = (instruction & 1u) != 0u;
        std::uint64_t result = 0;
        bool arithmetic_destination = false;
        switch (xo) {
        case 75: { // mulhw: upper 32 bits of signed word product
            if ((instruction & (1u << 10u)) != 0u) return StepResult::InvalidForm;
            const std::int64_t lhs = static_cast<std::int32_t>(gpr[ra] & 0xffffffffu);
            const std::int64_t rhs = static_cast<std::int32_t>(gpr[rb] & 0xffffffffu);
            const std::uint64_t product = static_cast<std::uint64_t>(lhs * rhs);
            const std::uint32_t high_word = static_cast<std::uint32_t>(product >> 32u);
            result = static_cast<std::uint64_t>(
                static_cast<std::int64_t>(static_cast<std::int32_t>(high_word)));
            gpr[rt_rs] = result;
            if (record) set_cr0_from_signed(cr, result, (xer & XER_SO) != 0u);
            pc = next_pc;
            return StepResult::Executed;
        }
        case 11: { // mulhwu: upper 32 bits of unsigned word product
            if ((instruction & (1u << 10u)) != 0u) return StepResult::InvalidForm;
            const std::uint64_t lhs = static_cast<std::uint32_t>(gpr[ra]);
            const std::uint64_t rhs = static_cast<std::uint32_t>(gpr[rb]);
            result = static_cast<std::uint32_t>((lhs * rhs) >> 32u);
            gpr[rt_rs] = result;
            if (record) {
                const std::int32_t signed_result = static_cast<std::int32_t>(
                    static_cast<std::uint32_t>(result));
                set_cr0_from_signed(cr, static_cast<std::uint64_t>(
                    static_cast<std::int64_t>(signed_result)), (xer & XER_SO) != 0u);
            }
            pc = next_pc;
            return StepResult::Executed;
        }
        case 233: { // mulld: low 64 bits of signed doubleword product
            if ((instruction & (1u << 10u)) != 0u) return StepResult::InvalidForm;
            const std::uint64_t lhs = gpr[ra];
            const std::uint64_t rhs = gpr[rb];
            result = lhs * rhs; // low 64 bits are identical for signed/unsigned multiplication
            gpr[rt_rs] = result;
            if (record) set_cr0_from_signed(cr, result, (xer & XER_SO) != 0u);
            pc = next_pc;
            return StepResult::Executed;
        }
        case 235: // mullw without OE
        case 747: { // mullwo: low 32 product bits; OE updates word overflow flags
            const std::int64_t lhs = static_cast<std::int32_t>(gpr[ra] & 0xffffffffu);
            const std::int64_t rhs = static_cast<std::int32_t>(gpr[rb] & 0xffffffffu);
            const std::int64_t product = lhs * rhs;
            const std::uint32_t low_word = static_cast<std::uint32_t>(product);
            result = static_cast<std::uint64_t>(
                static_cast<std::int64_t>(static_cast<std::int32_t>(low_word))); // PPC64 mullw sign-extends its word result.
            gpr[rt_rs] = result;
            if ((instruction & (1u << 10u)) != 0u) {
                const std::int64_t signed_low = static_cast<std::int32_t>(low_word);
                const bool overflow = product != signed_low;
                xer = (xer & ~XER_OV) | (overflow ? XER_OV : 0u);
                if (overflow) xer |= XER_SO;
            }
            if (record) {
                const std::int32_t signed_result = static_cast<std::int32_t>(low_word);
                set_cr_field(cr, 0u, signed_result < 0, signed_result > 0,
                             signed_result == 0, (xer & XER_SO) != 0u);
            }
            pc = next_pc;
            return StepResult::Executed;
        }
        case 73: { // mulhd: upper 64 bits of signed 128-bit product
            if ((instruction & (1u << 10u)) != 0u) return StepResult::InvalidForm;
            const __int128 lhs = static_cast<std::int64_t>(gpr[ra]);
            const __int128 rhs = static_cast<std::int64_t>(gpr[rb]);
            const __int128 product = lhs * rhs;
            result = static_cast<std::uint64_t>(
                static_cast<unsigned __int128>(product) >> 64u);
            gpr[rt_rs] = result;
            if (record) set_cr0_from_signed(cr, result, (xer & XER_SO) != 0u);
            pc = next_pc;
            return StepResult::Executed;
        }
        case 122: { // popcntb: count set bits independently in each source byte
            if (rb != 0u || record) return StepResult::InvalidForm;
            const std::uint64_t source = gpr[rt_rs];
            for (unsigned byte = 0u; byte < 8u; ++byte) {
                std::uint8_t value = static_cast<std::uint8_t>(source >> (byte * 8u));
                std::uint8_t count = 0u;
                while (value != 0u) {
                    count = static_cast<std::uint8_t>(count + (value & 1u));
                    value = static_cast<std::uint8_t>(value >> 1u);
                }
                result |= static_cast<std::uint64_t>(count) << (byte * 8u);
            }
            gpr[ra] = result;
            pc = next_pc;
            return StepResult::Executed;
        }
        case 378: { // popcntw: count set bits in each 32-bit word
            if (rb != 0u || record) return StepResult::InvalidForm;
            const std::uint64_t source = gpr[rt_rs];
            const auto count_word = [](std::uint32_t word) {
                unsigned count = 0u;
                while (word != 0u) {
                    count += word & 1u;
                    word >>= 1u;
                }
                return static_cast<std::uint32_t>(count);
            };
            const std::uint32_t high_count =
                count_word(static_cast<std::uint32_t>(source >> 32u));
            const std::uint32_t low_count =
                count_word(static_cast<std::uint32_t>(source));
            result = (static_cast<std::uint64_t>(high_count) << 32u) | low_count;
            gpr[ra] = result;
            pc = next_pc;
            return StepResult::Executed;
        }
        case 104: case 616: { // neg / nego: RT = -RA
            if (rb != 0u) return StepResult::InvalidForm;
            const std::uint64_t source = gpr[ra];
            result = std::uint64_t{0} - source;
            gpr[rt_rs] = result;
            if (xo == 616u) {
                const bool overflow = source == 0x8000000000000000ull;
                xer = (xer & ~XER_OV) | (overflow ? XER_OV : 0u);
                if (overflow) xer |= XER_SO;
            }
            if (record) set_cr0_from_signed(cr, result, (xer & XER_SO) != 0u);
            pc = next_pc;
            return StepResult::Executed;
        }
        case 40:  result = gpr[rb] - gpr[ra]; arithmetic_destination = true; break; // subf: RT = RB - RA
        case 266: result = gpr[ra] + gpr[rb]; arithmetic_destination = true; break; // add: RT = RA + RB
        case 200: case 712: { // subfze / subfzeo: RT = ~RA + XER[CA]
            if (rb != 0u) return StepResult::InvalidForm;
            const bool carry_in = (xer & 0x20000000u) != 0u;
            const std::uint64_t lhs = ~gpr[ra];
            result = lhs + (carry_in ? 1u : 0u);
            xer = (xer & ~0x20000000u) |
                  ((carry_in && lhs == ~std::uint64_t{0}) ? 0x20000000u : 0u);
            if (xo == 712u) {
                const __int128 signed_total =
                    static_cast<__int128>(static_cast<std::int64_t>(lhs)) +
                    static_cast<__int128>(carry_in ? 1 : 0);
                const bool overflow = signed_total > INT64_MAX || signed_total < INT64_MIN;
                xer = (xer & ~XER_OV) | (overflow ? XER_OV : 0u);
                if (overflow) xer |= XER_SO;
            }
            arithmetic_destination = true;
            break;
        }
        case 202: case 714: { // addze / addzeo: RT = RA + XER[CA]
            if (rb != 0u) return StepResult::InvalidForm;
            const std::uint64_t lhs = gpr[ra];
            const std::uint64_t carry_in = (xer & 0x20000000u) != 0u ? 1u : 0u;
            result = lhs + carry_in;
            xer = (xer & ~0x20000000u) |
                  (carry_in != 0u && result == 0u ? 0x20000000u : 0u);
            if (xo == 714u) {
                const __int128 signed_total =
                    static_cast<__int128>(static_cast<std::int64_t>(lhs)) +
                    static_cast<__int128>(carry_in);
                const bool overflow = signed_total > INT64_MAX || signed_total < INT64_MIN;
                xer = (xer & ~XER_OV) | (overflow ? XER_OV : 0u);
                if (overflow) xer |= XER_SO;
            }
            arithmetic_destination = true;
            break;
        }
        case 232: case 744: { // subfme / subfmeo: RT = ~RA + XER[CA] - 1
            if (rb != 0u) return StepResult::InvalidForm;
            const bool carry_in = (xer & 0x20000000u) != 0u;
            const std::uint64_t lhs = ~gpr[ra];
            result = lhs + (carry_in ? 0u : ~std::uint64_t{0});
            xer = (xer & ~0x20000000u) |
                  ((!carry_in && lhs != 0u) ? 0x20000000u : 0u);
            if (xo == 744u) {
                const __int128 signed_total =
                    static_cast<__int128>(static_cast<std::int64_t>(lhs)) +
                    static_cast<__int128>(carry_in ? 0 : -1);
                const bool overflow = signed_total > INT64_MAX || signed_total < INT64_MIN;
                xer = (xer & ~XER_OV) | (overflow ? XER_OV : 0u);
                if (overflow) xer |= XER_SO;
            }
            arithmetic_destination = true;
            break;
        }
        case 234: case 746: { // addme / addmeo: RT = RA + XER[CA] - 1
            if (rb != 0u) return StepResult::InvalidForm;
            const std::uint64_t lhs = gpr[ra];
            const bool carry_in = (xer & 0x20000000u) != 0u;
            result = lhs + (carry_in ? 0u : ~std::uint64_t{0});
            xer = (xer & ~0x20000000u) |
                  ((!carry_in && lhs != 0u) ? 0x20000000u : 0u);
            if (xo == 746u) {
                const __int128 signed_total =
                    static_cast<__int128>(static_cast<std::int64_t>(lhs)) +
                    static_cast<__int128>(carry_in ? 0 : -1);
                const bool overflow = signed_total > INT64_MAX || signed_total < INT64_MIN;
                xer = (xer & ~XER_OV) | (overflow ? XER_OV : 0u);
                if (overflow) xer |= XER_SO;
            }
            arithmetic_destination = true;
            break;
        }
        case 136: case 648: { // subfe / subfeo: RT = ~RA + RB + XER[CA]
            const std::uint64_t lhs = ~gpr[ra], rhs = gpr[rb];
            const std::uint64_t carry_in = (xer & 0x20000000u) != 0u ? 1u : 0u;
            const std::uint64_t partial = lhs + rhs;
            const bool carry_first = partial < lhs;
            result = partial + carry_in;
            const bool carry_second = result < partial;
            xer = (xer & ~0x20000000u) |
                  ((carry_first || carry_second) ? 0x20000000u : 0u);
            if (xo == 648u) {
                const __int128 signed_total =
                    static_cast<__int128>(static_cast<std::int64_t>(lhs)) +
                    static_cast<__int128>(static_cast<std::int64_t>(rhs)) +
                    static_cast<__int128>(carry_in);
                const bool overflow =
                    signed_total > static_cast<__int128>(INT64_MAX) ||
                    signed_total < static_cast<__int128>(INT64_MIN);
                xer = (xer & ~XER_OV) | (overflow ? XER_OV : 0u);
                if (overflow) xer |= XER_SO;
            }
            arithmetic_destination = true;
            break;
        }
        case 138: case 650: { // adde / addeo: RT = RA + RB + XER[CA]
            const std::uint64_t lhs = gpr[ra], rhs = gpr[rb];
            const std::uint64_t carry_in = (xer & 0x20000000u) != 0u ? 1u : 0u;
            const std::uint64_t partial = lhs + rhs;
            const bool carry_first = partial < lhs;
            result = partial + carry_in;
            const bool carry_second = result < partial;
            xer = (xer & ~0x20000000u) |
                  ((carry_first || carry_second) ? 0x20000000u : 0u);
            if (xo == 650u) {
                const __int128 signed_total =
                    static_cast<__int128>(static_cast<std::int64_t>(lhs)) +
                    static_cast<__int128>(static_cast<std::int64_t>(rhs)) +
                    static_cast<__int128>(carry_in);
                const bool overflow =
                    signed_total > static_cast<__int128>(INT64_MAX) ||
                    signed_total < static_cast<__int128>(INT64_MIN);
                xer = (xer & ~XER_OV) | (overflow ? XER_OV : 0u);
                if (overflow) xer |= XER_SO;
            }
            arithmetic_destination = true;
            break;
        }
        case 8: case 520: { // subfc / subfco: RB - RA, CA means no unsigned borrow
            const std::uint64_t lhs = gpr[ra], rhs = gpr[rb];
            result = rhs - lhs;
            arithmetic_destination = true;
            xer = (xer & ~0x20000000u) | (rhs >= lhs ? 0x20000000u : 0u);
            if (xo == 520u) {
                const bool overflow = (((rhs ^ lhs) & (rhs ^ result)) >> 63u) != 0u;
                xer = (xer & ~XER_OV) | (overflow ? XER_OV : 0u);
                if (overflow) xer |= XER_SO;
            }
            break;
        }
        case 10: case 522: { // addc / addco: CA is unsigned carry-out
            const std::uint64_t lhs = gpr[ra], rhs = gpr[rb];
            result = lhs + rhs;
            arithmetic_destination = true;
            xer = (xer & ~0x20000000u) | (result < lhs ? 0x20000000u : 0u);
            if (xo == 522u) {
                const bool overflow = ((~(lhs ^ rhs) & (lhs ^ result)) >> 63u) != 0u;
                xer = (xer & ~XER_OV) | (overflow ? XER_OV : 0u);
                if (overflow) xer |= XER_SO;
            }
            break;
        }
        case 552: { // subfo: subtract with overflow recording
            const std::uint64_t lhs = gpr[ra], rhs = gpr[rb];
            result = rhs - lhs;
            arithmetic_destination = true;
            const bool overflow = (((rhs ^ lhs) & (rhs ^ result)) >> 63u) != 0u;
            xer = (xer & ~XER_OV) | (overflow ? XER_OV : 0u);
            if (overflow) xer |= XER_SO;
            break;
        }
        case 778: { // addo: add with overflow recording
            const std::uint64_t lhs = gpr[ra], rhs = gpr[rb];
            result = lhs + rhs;
            arithmetic_destination = true;
            const bool overflow = ((~(lhs ^ rhs) & (lhs ^ result)) >> 63u) != 0u;
            xer = (xer & ~XER_OV) | (overflow ? XER_OV : 0u);
            if (overflow) xer |= XER_SO;
            break;
        }
        case 58: { // cntlzd: count leading zero bits in the 64-bit doubleword
            const std::uint64_t word = gpr[rt_rs];
            unsigned count = 0u;
            while (count < 64u &&
                   (word & (std::uint64_t{1} << (63u - count))) == 0u) {
                ++count;
            }
            result = count;
            break;
        }
        case 26: { // cntlzw: count leading zero bits in the low 32-bit word
            const std::uint32_t word = static_cast<std::uint32_t>(gpr[rt_rs]);
            unsigned count = 0u;
            while (count < 32u && (word & (std::uint32_t{1} << (31u - count))) == 0u) {
                ++count;
            }
            result = count;
            break;
        }
        case 28:  result = gpr[rt_rs] & gpr[rb]; break; // and
        case 444: result = gpr[rt_rs] | gpr[rb]; break; // or
        case 316: result = gpr[rt_rs] ^ gpr[rb]; break; // xor
        case 27: { // sld: 64-bit logical left shift
            const std::uint64_t amount = gpr[rb] & 0x3fu;
            result = (amount & 0x20u) != 0u ? 0u : (gpr[rt_rs] << amount);
            break;
        }
        case 539: { // srd: 64-bit logical right shift
            const std::uint64_t amount = gpr[rb] & 0x3fu;
            result = (amount & 0x20u) != 0u ? 0u : (gpr[rt_rs] >> amount);
            break;
        }
        case 794: { // srad: 64-bit arithmetic right shift
            const std::uint64_t source = gpr[rt_rs];
            const unsigned amount = static_cast<unsigned>(gpr[rb] & 0x3fu);
            const bool negative = (source >> 63u) != 0u;
            if (amount == 0u) {
                result = source;
            } else {
                result = source >> amount;
                if (negative) result |= (~std::uint64_t{0} << (64u - amount));
            }
            const bool discarded_one = negative && amount != 0u &&
                (source & ((std::uint64_t{1} << amount) - 1u)) != 0u;
            xer = (xer & ~0x20000000u) | (discarded_one ? 0x20000000u : 0u);
            break;
        }
        case 24: { // slw
            const unsigned amount = static_cast<unsigned>(gpr[rb] & 0x3fu);
            const std::uint32_t word = static_cast<std::uint32_t>(gpr[rt_rs]);
            result = amount >= 32u ? 0u : static_cast<std::uint32_t>(word << amount);
            break;
        }
        case 536: { // srw
            const unsigned amount = static_cast<unsigned>(gpr[rb] & 0x3fu);
            const std::uint32_t word = static_cast<std::uint32_t>(gpr[rt_rs]);
            result = amount >= 32u ? 0u : (word >> amount);
            break;
        }
        case 792: { // sraw
            const unsigned amount = static_cast<unsigned>(gpr[rb] & 0x3fu);
            const std::uint32_t word = static_cast<std::uint32_t>(gpr[rt_rs]);
            const std::int32_t signed_word = static_cast<std::int32_t>(word);
            const bool negative = signed_word < 0;
            const std::uint32_t shifted = amount >= 32u
                ? (negative ? 0xffffffffu : 0u)
                : static_cast<std::uint32_t>(signed_word >> amount);
            result = static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int32_t>(shifted)));
            const bool discarded_one = negative && amount != 0u &&
                (amount >= 32u ? word != 0u :
                 (word & ((std::uint32_t{1} << amount) - 1u)) != 0u);
            xer = (xer & ~0x20000000u) | (discarded_one ? 0x20000000u : 0u);
            break;
        }
        case 954: { // extsb: sign-extend low byte
            result = static_cast<std::uint64_t>(
                static_cast<std::int64_t>(static_cast<std::int8_t>(gpr[rt_rs] & 0xffu)));
            break;
        }
        case 922: { // extsh: sign-extend low halfword
            result = static_cast<std::uint64_t>(
                static_cast<std::int64_t>(static_cast<std::int16_t>(gpr[rt_rs] & 0xffffu)));
            break;
        }
        case 986: { // extsw: sign-extend low word
            result = static_cast<std::uint64_t>(
                static_cast<std::int64_t>(static_cast<std::int32_t>(gpr[rt_rs] & 0xffffffffu)));
            break;
        }
        case 824: { // srawi: SH is encoded in the RB field
            const unsigned amount = rb;
            const std::uint32_t word = static_cast<std::uint32_t>(gpr[rt_rs]);
            const std::int32_t signed_word = static_cast<std::int32_t>(word);
            const bool negative = signed_word < 0;
            const std::uint32_t shifted = amount == 0u ? word :
                static_cast<std::uint32_t>(signed_word >> amount);
            result = static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int32_t>(shifted)));
            const bool discarded_one = negative && amount != 0u &&
                (word & ((std::uint32_t{1} << amount) - 1u)) != 0u;
            xer = (xer & ~0x20000000u) | (discarded_one ? 0x20000000u : 0u);
            break;
        }
        default: return StepResult::InvalidInstruction;
        }
        if (arithmetic_destination) gpr[rt_rs] = result;
        else gpr[ra] = result;
        if (record) set_cr0_from_signed(cr, result, (xer & XER_SO) != 0u);
        pc = next_pc;
        return StepResult::Executed;
    }

    if (opcode == 20u || opcode == 21u || opcode == 23u) {
        // RLWIMI / RLWINM / RLWNM: 32-bit rotate-left followed by PPC bit mask.
        const unsigned shift = opcode == 23u
            ? static_cast<unsigned>(gpr[(instruction >> 11u) & 31u] & 31u)
            : ((instruction >> 11u) & 31u);
        const unsigned mb = (instruction >> 6u) & 31u;
        const unsigned me = (instruction >> 1u) & 31u;
        const std::uint32_t source = static_cast<std::uint32_t>(gpr[rt_rs]);
        const std::uint32_t rotated = shift == 0u
            ? source
            : static_cast<std::uint32_t>((source << shift) | (source >> (32u - shift)));
        std::uint32_t mask = 0u;
        for (unsigned bit = mb;; bit = (bit + 1u) & 31u) {
            mask |= (std::uint32_t{1} << (31u - bit));
            if (bit == me) break;
        }
        std::uint32_t result = rotated & mask;
        if (opcode == 20u) {
            const std::uint32_t previous = static_cast<std::uint32_t>(gpr[ra]);
            result = (previous & ~mask) | result;
        }
        gpr[ra] = result;
        if ((instruction & 1u) != 0u)
            set_cr0_from_unsigned(cr, result, (xer & XER_SO) != 0u);
        pc = next_pc;
        return StepResult::Executed;
    }

    switch (opcode) {
    case 10: { // cmpli (unsigned immediate compare)
        // Bit 22 is reserved in the compare D-form encoding.
        if ((instruction & (1u << 22u)) != 0u) return StepResult::InvalidForm;
        const unsigned field = (instruction >> 23u) & 7u;
        const bool is_64 = (instruction & (1u << 21u)) != 0u;
        const std::uint64_t lhs = is_64 ? gpr[ra]
            : static_cast<std::uint32_t>(gpr[ra]);
        const std::uint64_t rhs = immediate;
        set_cr_field(cr, field, lhs < rhs, lhs > rhs, lhs == rhs);
        pc = next_pc; return StepResult::Executed;
    }
    case 11: { // cmpi (signed immediate compare)
        // Bit 22 is reserved in the compare D-form encoding.
        if ((instruction & (1u << 22u)) != 0u) return StepResult::InvalidForm;
        const unsigned field = (instruction >> 23u) & 7u;
        const bool is_64 = (instruction & (1u << 21u)) != 0u;
        const std::int64_t lhs = is_64
            ? static_cast<std::int64_t>(gpr[ra])
            : static_cast<std::int32_t>(gpr[ra] & 0xffffffffu);
        const std::int64_t rhs = static_cast<std::int16_t>(immediate);
        set_cr_field(cr, field, lhs < rhs, lhs > rhs, lhs == rhs);
        pc = next_pc; return StepResult::Executed;
    }
    case 7: { // mulli: low 64 bits of RA * sign-extended SI
        const std::int64_t signed_immediate = static_cast<std::int16_t>(immediate);
        gpr[rt_rs] = gpr[ra] * static_cast<std::uint64_t>(signed_immediate);
        pc = next_pc;
        return StepResult::Executed;
    }
    case 8: { // subfic: RT = sign-extended SI - RA; CA indicates no unsigned borrow
        const std::uint64_t signed_immediate = static_cast<std::uint64_t>(
            static_cast<std::int64_t>(static_cast<std::int16_t>(immediate)));
        gpr[rt_rs] = signed_immediate - gpr[ra];
        xer = (xer & ~0x20000000u) |
              (signed_immediate >= gpr[ra] ? 0x20000000u : 0u);
        pc = next_pc;
        return StepResult::Executed;
    }
    case 12: case 13: { // addic / addic.: add signed SI and record unsigned carry-out
        const std::uint64_t signed_immediate = static_cast<std::uint64_t>(
            static_cast<std::int64_t>(static_cast<std::int16_t>(immediate)));
        const std::uint64_t lhs = gpr[ra];
        const std::uint64_t sum = lhs + signed_immediate;
        gpr[rt_rs] = sum;
        xer = (xer & ~0x20000000u) | (sum < lhs ? 0x20000000u : 0u);
        if (opcode == 13u) set_cr0_from_signed(cr, sum, (xer & XER_SO) != 0u);
        pc = next_pc;
        return StepResult::Executed;
    }
    case 14: // addi
        gpr[rt_rs] = base + static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int16_t>(immediate)));
        pc = next_pc; return StepResult::Executed;
    case 15: // addis
        gpr[rt_rs] = base + static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int16_t>(immediate)) * 65536);
        pc = next_pc; return StepResult::Executed;
    case 16: { // bc: conditional branch using CR and CTR tests
        const unsigned bo = (instruction >> 21u) & 31u;
        const unsigned bi = (instruction >> 16u) & 31u;
        const std::uint32_t displacement = instruction & 0x0000fffcu;
        const std::int64_t signed_displacement = sign_extend(displacement, 16u);
        const bool absolute = (instruction & 2u) != 0u;
        const bool link = (instruction & 1u) != 0u;

        bool ctr_ok = true;
        if ((bo & 0x04u) == 0u) {
            --ctr;
            const bool ctr_nonzero = ctr != 0u;
            ctr_ok = ctr_nonzero != ((bo & 0x02u) != 0u);
        }
        bool condition_ok = true;
        if ((bo & 0x10u) == 0u) {
            const bool cr_bit = ((cr >> (31u - bi)) & 1u) != 0u;
            condition_ok = cr_bit == ((bo & 0x08u) != 0u);
        }
        if (link) lr = next_pc;
        if (ctr_ok && condition_ok) {
            pc = absolute ? static_cast<std::uint64_t>(signed_displacement)
                          : pc + static_cast<std::uint64_t>(signed_displacement);
        } else {
            pc = next_pc;
        }
        return StepResult::Executed;
    }
    case 24: // ori
        gpr[ra] = gpr[rt_rs] | immediate; pc = next_pc; return StepResult::Executed;
    case 25: // oris
        gpr[ra] = gpr[rt_rs] | (static_cast<std::uint64_t>(immediate) << 16u); pc = next_pc; return StepResult::Executed;
    case 26: // xori
        gpr[ra] = gpr[rt_rs] ^ immediate; pc = next_pc; return StepResult::Executed;
    case 28: // andi.
        gpr[ra] = gpr[rt_rs] & immediate;
        set_cr0_from_unsigned(cr, gpr[ra], (xer & XER_SO) != 0u);
        pc = next_pc; return StepResult::Executed;
    case 58: { // ld / ldu / lwa DS-form
        const unsigned ds_xo = instruction & 3u;
        if (ds_xo == 3u) return StepResult::InvalidForm;
        if (ds_xo == 1u && (ra == 0u || ra == rt_rs)) return StepResult::InvalidForm;
        std::uint32_t address = 0;
        const auto displacement = static_cast<std::int16_t>(instruction & 0xfffcu);
        if (!resolve_guest_address(base, displacement, address))
            return StepResult::MemoryOutOfBounds;
        if (ds_xo == 2u) {
            std::uint32_t word = 0;
            const auto access = bus.read32(address, word);
            if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
            if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
            gpr[rt_rs] = static_cast<std::uint64_t>(
                static_cast<std::int64_t>(static_cast<std::int32_t>(word)));
        } else {
            std::uint64_t value = 0;
            const auto access = bus.read64(address, value);
            if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
            if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
            gpr[rt_rs] = value;
            if (ds_xo == 1u) gpr[ra] = address;
        }
        pc = next_pc; return StepResult::Executed;
    }
    case 62: { // std / stdu DS-form
        const unsigned ds_xo = instruction & 3u;
        if (ds_xo > 1u) return StepResult::InvalidForm;
        if (ds_xo == 1u && ra == 0u) return StepResult::InvalidForm;
        std::uint32_t address = 0;
        const auto displacement = static_cast<std::int16_t>(instruction & 0xfffcu);
        if (!resolve_guest_address(base, displacement, address))
            return StepResult::MemoryOutOfBounds;
        const auto access = bus.write64(address, gpr[rt_rs]);
        if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
        if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
        if (ds_xo == 1u) gpr[ra] = address;
        pc = next_pc; return StepResult::Executed;
    }
    case 40: { // lhz
        std::uint16_t value = 0;
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        const auto access = bus.read16(address, value);
        if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
        if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
        gpr[rt_rs] = value; pc = next_pc; return StepResult::Executed;
    }
    case 41: case 43: { // lhzu / lhau (halfword load with update)
        if (ra == 0u || ra == rt_rs) return StepResult::InvalidForm;
        std::uint16_t value = 0;
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        const auto access = bus.read16(address, value);
        if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
        if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
        gpr[rt_rs] = opcode == 41u
            ? static_cast<std::uint64_t>(value)
            : static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int16_t>(value)));
        gpr[ra] = address;
        pc = next_pc; return StepResult::Executed;
    }
    case 42: { // lha
        std::uint16_t value = 0;
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        const auto access = bus.read16(address, value);
        if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
        if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
        gpr[rt_rs] = static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int16_t>(value)));
        pc = next_pc; return StepResult::Executed;
    }
    case 44: { // sth
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        const auto access = bus.write16(address, static_cast<std::uint16_t>(gpr[rt_rs]));
        if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
        if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
        pc = next_pc; return StepResult::Executed;
    }
    case 46: { // lmw: load multiple words through GPR31
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        if ((address & 3u) != 0u) return StepResult::MemoryMisaligned;
        const std::size_t count = 32u - rt_rs;
        const std::size_t byte_count = count * 4u;
        if (address > memory.size() || byte_count > memory.size() - address)
            return StepResult::MemoryOutOfBounds;
        std::array<std::uint32_t, 32> values{};
        for (unsigned reg = rt_rs; reg < 32u; ++reg) {
            const auto access = bus.read32(
                address + static_cast<std::uint32_t>((reg - rt_rs) * 4u),
                values[reg]);
            if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
            if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
        }
        for (unsigned reg = rt_rs; reg < 32u; ++reg) gpr[reg] = values[reg];
        pc = next_pc; return StepResult::Executed;
    }
    case 47: { // stmw: store multiple words through GPR31
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        if ((address & 3u) != 0u) return StepResult::MemoryMisaligned;
        const std::size_t count = 32u - rt_rs;
        const std::size_t byte_count = count * 4u;
        if (address > memory.size() || byte_count > memory.size() - address)
            return StepResult::MemoryOutOfBounds;
        for (unsigned reg = rt_rs; reg < 32u; ++reg) {
            const auto access = bus.write32(
                address + static_cast<std::uint32_t>((reg - rt_rs) * 4u),
                static_cast<std::uint32_t>(gpr[reg]));
            if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
            if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
        }
        pc = next_pc; return StepResult::Executed;
    }
    case 45: { // sthu (update-form halfword store)
        if (ra == 0u) return StepResult::InvalidForm;
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        const auto access = bus.write16(address, static_cast<std::uint16_t>(gpr[rt_rs]));
        if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
        if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
        gpr[ra] = address;
        pc = next_pc; return StepResult::Executed;
    }
    case 33: { // lwzu (update-form word load)
        if (ra == 0u || ra == rt_rs) return StepResult::InvalidForm;
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        std::uint32_t value = 0;
        const auto access = bus.read32(address, value);
        if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
        if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
        gpr[rt_rs] = value;
        gpr[ra] = address;
        pc = next_pc; return StepResult::Executed;
    }
    case 37: { // stwu (update-form word store)
        if (ra == 0u) return StepResult::InvalidForm;
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        const auto access = bus.write32(address, static_cast<std::uint32_t>(gpr[rt_rs]));
        if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
        if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
        gpr[ra] = address;
        pc = next_pc; return StepResult::Executed;
    }
    case 32: { // lwz
        std::uint32_t value = 0;
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        const auto access = bus.read32(address, value);
        if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
        if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
        gpr[rt_rs] = value; pc = next_pc; return StepResult::Executed;
    }
    case 34: { // lbz
        std::uint8_t value = 0;
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        if (bus.read8(address, value) != MemoryAccessResult::Success) return StepResult::MemoryOutOfBounds;
        gpr[rt_rs] = value; pc = next_pc; return StepResult::Executed;
    }
    case 35: { // lbzu
        if (ra == 0u || ra == rt_rs) return StepResult::InvalidForm;
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        std::uint8_t value = 0;
        if (bus.read8(address, value) != MemoryAccessResult::Success)
            return StepResult::MemoryOutOfBounds;
        gpr[rt_rs] = value;
        gpr[ra] = address;
        pc = next_pc; return StepResult::Executed;
    }
    case 36: { // stw
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        const auto access = bus.write32(address, static_cast<std::uint32_t>(gpr[rt_rs]));
        if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
        if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
        pc = next_pc; return StepResult::Executed;
    }
    case 38: { // stb
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        if (bus.write8(address, static_cast<std::uint8_t>(gpr[rt_rs])) != MemoryAccessResult::Success) return StepResult::MemoryOutOfBounds;
        pc = next_pc; return StepResult::Executed;
    }
    case 39: { // stbu
        if (ra == 0u) return StepResult::InvalidForm;
        std::uint32_t address = 0;
        if (!resolve_guest_address(base, static_cast<std::int16_t>(immediate), address))
            return StepResult::MemoryOutOfBounds;
        if (bus.write8(address, static_cast<std::uint8_t>(gpr[rt_rs])) != MemoryAccessResult::Success)
            return StepResult::MemoryOutOfBounds;
        gpr[ra] = address;
        pc = next_pc; return StepResult::Executed;
    }
    case 18: { // b; LK updates LR
        const std::uint32_t displacement = instruction & 0x03fffffcu;
        const std::int64_t signed_displacement = sign_extend(displacement, 26u);
        const bool absolute = (instruction & 2u) != 0u;
        if ((instruction & 1u) != 0u) lr = next_pc;
        pc = absolute ? static_cast<std::uint64_t>(signed_displacement)
                      : pc + static_cast<std::uint64_t>(signed_displacement);
        return StepResult::Executed;
    }
    default: return StepResult::InvalidInstruction;
    }
}

StepResult PpcCpu::step_from_memory() {
    if ((pc & 3u) != 0u) return StepResult::MemoryMisaligned;
    if (pc > 0xffffffffull) return StepResult::MemoryOutOfBounds;
    std::uint32_t instruction = 0;
    const auto access = bus.read32(static_cast<std::uint32_t>(pc), instruction);
    if (access == MemoryAccessResult::OutOfBounds) return StepResult::MemoryOutOfBounds;
    if (access == MemoryAccessResult::Misaligned) return StepResult::MemoryMisaligned;
    return step_detailed(instruction);
}

StepResult PpcCpu::run_steps(std::size_t max_steps, std::size_t& executed_steps) {
    executed_steps = 0;
    while (executed_steps < max_steps) {
        const StepResult result = step_from_memory();
        if (result != StepResult::Executed) return result;
        ++executed_steps;
    }
    return StepResult::Executed;
}

std::uint32_t PpcCpu::decode_big_endian(const std::array<std::uint8_t, 4>& b) {
    return (static_cast<std::uint32_t>(b[0]) << 24u) |
           (static_cast<std::uint32_t>(b[1]) << 16u) |
           (static_cast<std::uint32_t>(b[2]) << 8u) | b[3];
}
} // namespace x360
