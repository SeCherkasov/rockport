#include "game/lua/memory/object_size_encoding.h"

#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {

unsigned ObjectSizeEncoding::Pack(unsigned size) {
    unsigned exponent = 0;
    while (size >= 8u) {
        // Native INC is a raw word operation, including FFFFFFFF -> 0.
        size = (size + 1u) >> 1;
        ++exponent;
    }
    return (exponent << 3) | size;
}

int ObjectSizeEncoding::FloorLog2(unsigned size) {
    const auto* const logarithms = reinterpret_cast<const unsigned char*>(
        NFS_AT(rdata_008A3FC7));
    if (size >= 0x10000u) {
        if (size >= 0x1000000u) return logarithms[size >> 24] + 24;
        return logarithms[(size >> 16) & 0xffu] + 16;
    }
    if (size >= 0x100u) return logarithms[(size >> 8) & 0xffu] + 8;
    if (size == 0) return -1;
    return logarithms[size & 0xffu];
}

}  // namespace nfs::lua
