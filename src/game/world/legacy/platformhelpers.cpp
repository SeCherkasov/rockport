#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Bodies of zPlatform.obj that have no file of their own yet.

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// Push three words onto the array at 0x00982AC4, whose element is 0x18 bytes
// and whose count is at 0x00982AD0. The three land at +0x04, +0x08 and +0x0C of
// the element — the first four bytes are left alone, which is why this is not a
// copy of the whole thing.
//
// Base and count are re-read for each of the three stores. That is not caution
// on the compiler's part being reproduced for its own sake: the array is a
// global and the stores go through it, so nothing licenses hoisting them.
void* PushThreeWords(const unsigned* values) {
    void* base = nullptr;
    for (unsigned i = 0; i < 3; ++i) {
        const unsigned count = NFS_OBJ(bss_00982AD0);
        base = NFS_OBJ(bss_00982AC4, .field_00);
        *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(base) +
                                     count * 0x18 + 4 + i * 4) = values[i];
    }
    ++NFS_OBJ(bss_00982AD0);
    return base;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006bec20, nfs::world::PushThreeWords);
NFS_DIAGNOSTIC_CODE(0x006bec20, nfs::world::PushThreeWords);
NFS_BIND_CODE(0x006bed00, nfs::world::PushThreeWords);
NFS_DIAGNOSTIC_CODE(0x006bed00, nfs::world::PushThreeWords);
