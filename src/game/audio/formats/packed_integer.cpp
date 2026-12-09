#include "game/audio/formats/packed_integer.h"
#include "core/hook.h"

namespace nfs::audio {
int ReadSignedBigEndian(const unsigned char* bytes, unsigned width) {
    unsigned value = 0;
    for (unsigned remaining = width; remaining != 0; --remaining) {
        value = (value << 8) + *bytes;
        bytes = reinterpret_cast<const unsigned char*>(
            reinterpret_cast<unsigned>(bytes) + 1u);
    }
    int result = __builtin_bit_cast(int, value);
    switch (width) {
    case 1: if (result > 0x7f) result -= 0x100; break;
    case 2: if (result > 0x7fff) result -= 0x10000; break;
    case 3: if (result > 0x7fffff) result -= 0x1000000; break;
    }
    return result;
}
} // namespace nfs::audio
NFS_BIND_CODE(0x008244ac, nfs::audio::ReadSignedBigEndian);
NFS_DIAGNOSTIC_CODE(0x008244ac, nfs::audio::ReadSignedBigEndian);
