#include "x360/xex2_header.hpp"
namespace x360 {
namespace {
bool read_be32(const std::vector<std::uint8_t>& b, std::size_t p, std::uint32_t& v) {
    if (p > b.size() || b.size() - p < 4u) return false;
    v = (static_cast<std::uint32_t>(b[p]) << 24u) |
        (static_cast<std::uint32_t>(b[p+1]) << 16u) |
        (static_cast<std::uint32_t>(b[p+2]) << 8u) | b[p+3];
    return true;
}
}
bool inspect_xex2_header(const std::vector<std::uint8_t>& b, Xex2HeaderInfo& out) {
    if (b.size() < 24u || b[0] != 'X' || b[1] != 'E' || b[2] != 'X' || b[3] != '2') return false;
    std::uint32_t count = 0;
    Xex2HeaderInfo parsed;
    if (!read_be32(b, 4, parsed.module_flags) ||
        !read_be32(b, 8, parsed.image_offset) ||
        !read_be32(b, 16, parsed.security_info_offset) ||
        !read_be32(b, 20, count)) return false;
    if (count > 256u || static_cast<std::uint64_t>(24u) + static_cast<std::uint64_t>(count) * 8u > b.size()) return false;
    parsed.optional_headers.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        XexOptionalHeader item;
        const std::size_t pos = 24u + static_cast<std::size_t>(i) * 8u;
        if (!read_be32(b, pos, item.key) || !read_be32(b, pos + 4u, item.value)) return false;
        parsed.optional_headers.push_back(item);
    }
    out = parsed;
    return true;
}
}
