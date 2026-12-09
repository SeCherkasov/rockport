#pragma once
#include <cstddef>
namespace nfs::math {
constexpr std::size_t QuickSplineField(unsigned offset) {
#if defined(__x86_64__)
    if (offset == 0x24) return 0x28;
    if (offset == 0x28) return 0x30;
#endif
    return offset;
}
} // namespace nfs::math
