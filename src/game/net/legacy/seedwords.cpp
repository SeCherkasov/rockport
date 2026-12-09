#include "core/hook.h"
#include "core/original.h"

// A three-field seed among the net library helpers of 0x00844150 to
// 0x008443D0 (net/release.cpp). No caller or reference in the image;
// placed by its neighbours. Belongs next to net/statuscode.cpp.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x008442D0, 18 bytes. Stores the word 0x8000 at +0x40 of the target,
// then the source's byte +0x08 less one at +0x43 and at +0x42, in that
// order (the byte is read after the word is stored). The source in eax and
// the target in ecx, both read unwritten: regparm(3) with edx unused. eax
// leaves with its low byte replaced, which nothing reads. Bare `ret`.
void NFS_REGPARM3 Seed_8442d0(const void* source, unsigned,
                              void* target) {
    At<unsigned short>(target, 0x40) = 0x8000u;
    const unsigned char value = static_cast<unsigned char>(
        At<const unsigned char>(const_cast<void*>(source), 0x8) - 1u);
    At<unsigned char>(target, 0x43) = value;
    At<unsigned char>(target, 0x42) = value;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008442d0, nfs::net::Seed_8442d0);
NFS_DIAGNOSTIC_CODE(0x008442d0, nfs::net::Seed_8442d0);
