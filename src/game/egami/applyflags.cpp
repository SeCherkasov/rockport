#include "core/hook.h"
#include "core/original.h"

namespace nfs::b15 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b15

namespace nfs::egami {

// =========================================================== unknown ====

using nfs::b15::At;

// 0x007E9EF0. Three flags of the source are folded into the word at +0x0 of
// the target, one at a time, and the word is stored back after each. The
// first two instructions clear bit 8 and set it again, which is a set and
// nothing else. Afterwards +0x4, +0x8 and +0xC are zeroed.
void NFS_THISCALL ApplyFlags_7e9ef0(void* self, const void* source) {
    unsigned flags = At<unsigned>(self, 0);
    flags |= 0x100u;
    At<unsigned>(self, 0) = flags;

    flags &= ~0x400u;
    if (At<unsigned>(source, 0x8) == 1u) { flags |= 0x400u; }
    At<unsigned>(self, 0) = flags;

    flags &= ~0x800u;
    if (At<unsigned>(source, 0xc) == 1u) { flags |= 0x800u; }
    At<unsigned>(self, 0) = flags;

    flags &= ~0x200u;
    if (At<unsigned>(source, 0x10) == 1u) { flags |= 0x200u; }
    At<unsigned>(self, 0) = flags;

    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x4) = 0u;
}

}  // namespace nfs::egami

NFS_BIND_CODE(0x007e9ef0, nfs::egami::ApplyFlags_7e9ef0);
NFS_DIAGNOSTIC_CODE(0x007e9ef0, nfs::egami::ApplyFlags_7e9ef0);
