#pragma once
#include <cstdint>
#include <vector>

namespace x360 {
struct XexOptionalHeader { std::uint32_t key = 0; std::uint32_t value = 0; };
struct Xex2HeaderInfo {
    std::uint32_t module_flags = 0;
    std::uint32_t image_offset = 0;
    std::uint32_t security_info_offset = 0;
    std::vector<XexOptionalHeader> optional_headers;
};
// Reads public container metadata only. No decryption, patching, or execution.
bool inspect_xex2_header(const std::vector<std::uint8_t>& bytes, Xex2HeaderInfo& out);
}
