#pragma once
#include <cstdint>
namespace nfs::frontend {
// 586130 supplies the current UTF16 address's low word to kerning. Keep that
// numerical key explicit on native runtimes rather than narrowing a pointer.
struct FontTextRun {
    const unsigned short* text;
    std::uint16_t addressKey;
    FontTextRun Slice(unsigned count) const {
        return {text+count,static_cast<std::uint16_t>(addressKey+count*2u)};
    }
};
} // namespace nfs::frontend
