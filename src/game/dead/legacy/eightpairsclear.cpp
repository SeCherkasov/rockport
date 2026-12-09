#include "core/hook.h"
#include "core/original.h"

// EightPairsClear, zCamera.obj.

namespace nfs::dead {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


// Tests whether all eight records have their half-word cleared.
// The result covers the whole array; the
// answer is the AND of eight — the original short-circuits on the first
// non-zero, which is what a && chain compiles to anyway.
int NFS_THISCALL EightPairsClear(const void* self) {
    for (unsigned base = 0x2c; base <= 8 * 0x2c; base += 0x2c) {
        if (At<unsigned short>(const_cast<void*>(self), base) != 0) {
            return 0;
        }
    }
    return 1;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x0046a520, nfs::dead::EightPairsClear);
NFS_DIAGNOSTIC_CODE(0x0046a520, nfs::dead::EightPairsClear);
NFS_BIND_CODE(0x00649d30, nfs::dead::EightPairsClear);
NFS_DIAGNOSTIC_CODE(0x00649d30, nfs::dead::EightPairsClear);
