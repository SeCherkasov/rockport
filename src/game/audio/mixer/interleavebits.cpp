#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::sweep29 {

namespace {

// 0x006FFF90, 337 bytes.  `ret 8`: two signed arguments, a sixty-four bit
// answer in edx:eax.  Every other bit of the first argument is kept where it
// lands, and the second is spread and doubled so its bits fall between them.

unsigned long long SpreadToEvenBits(int value) {
    unsigned long long wide =
        static_cast<unsigned long long>(static_cast<long long>(value));
    wide = (wide | (wide << 16)) & 0x0000ffff0000ffffull;
    wide = (wide | (wide << 8)) & 0x00ff00ff00ff00ffull;
    wide = (wide | (wide << 4)) & 0x0f0f0f0f0f0f0f0full;
    wide = (wide | (wide << 2)) & 0x3333333333333333ull;
    return wide;
}

}  // namespace

long long NFS_STDCALL InterleaveBits_6fff90(int first, int second) {
    const unsigned long long kept = SpreadToEvenBits(first);
    const unsigned long long spread = SpreadToEvenBits(second);
    const unsigned long long doubled = spread | (spread << 1);
    const unsigned long long woven =
        ((doubled ^ kept) & 0x2aaaaaaaaaaaaaaaull) ^ doubled;
    return static_cast<long long>((woven << 1) |
                                  (kept & 0x5555555555555555ull));
}

}  // namespace nfs::sweep29

NFS_BIND_CODE(0x006fff90, nfs::sweep29::InterleaveBits_6fff90);
NFS_DIAGNOSTIC_CODE(0x006fff90, nfs::sweep29::InterleaveBits_6fff90);
