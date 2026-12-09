#pragma once
#include <algorithm>
namespace nfs::math {
// Select the payload after FLD binary32 followed by a binary32 memory
// arithmetic instruction. The arithmetic itself must still execute first.
inline unsigned SelectLoadedFloatNaN(unsigned loaded, unsigned memory, unsigned answer) {
    if ((loaded & 0x7fffffffu) <= 0x7f800000u ||
        (memory & 0x7fffffffu) <= 0x7f800000u) return answer;
    const unsigned a = loaded | 0x400000u, b = memory | 0x400000u;
    // FLD already quieted the register operand; a memory SNaN loses to it.
    if ((memory & 0x400000u) == 0) return a;
    if ((a & 0x7fffffffu) > (b & 0x7fffffffu)) return a;
    if ((a & 0x7fffffffu) < (b & 0x7fffffffu)) return b;
    return std::min(a, b);
}
}
