#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/playback/cache_crc_table.h"

// CacheFlush, Crc32, Device, WriteThroughCache, EA library unit 13.

namespace nfs::sweep53 {

// ---------------------------------------------------------------------------
// The runtime's own string and hashing primitives.
// ---------------------------------------------------------------------------

// 0x007f0fea and 0x007f73e1, byte for byte the same body over two different
// tables. A CRC-32 whose seed is the first four bytes of the buffer itself:
// they are read big-endian, complemented, and the remaining bytes are folded
// in one at a time. Fewer than four bytes answer zero.
//
// Written out twice rather than as one template on the table address: a
// template argument reaches `make abi` demangled and the check then fails to
// find the replacement in the module at all.
static inline int Crc32Over(const void* data, int length, const unsigned* table) {
    if (length < 4) {
        return 0;
    }
    const unsigned char* p = static_cast<const unsigned char*>(data);
    unsigned crc = (static_cast<unsigned>(p[0]) << 24) |
                   (static_cast<unsigned>(p[1]) << 16) |
                   (static_cast<unsigned>(p[2]) << 8) |
                   static_cast<unsigned>(p[3]);
    p += 4;
    length -= 4;
    crc = ~crc;
    while (length > 0) {
        crc = ((crc << 8) | *p) ^ table[crc >> 24];
        ++p;
        --length;
    }
    return static_cast<int>(~crc);
}

int Crc32_7f73e1(const void* data, int length) {
    return Crc32Over(data, length, ::nfs::video::CacheCrcWords());
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f73e1, nfs::sweep53::Crc32_7f73e1);
NFS_DIAGNOSTIC_CODE(0x007f73e1, nfs::sweep53::Crc32_7f73e1);
