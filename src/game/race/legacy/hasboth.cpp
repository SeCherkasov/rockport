#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// HasBoth, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005E2720, 23 bytes. 1 when bits 0 and 1 of the byte at +0x2 are both
// set, else 0 (all of eax). Thiscall, bare `ret`.
int NFS_THISCALL HasBoth_5e2720(void* self) {
    const unsigned char flags = At<unsigned char>(self, 0x2);
    if ((flags & 1u) == 0u) {
        return 0;
    }
    return ((flags >> 1) & 1u) != 0u ? 1 : 0;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005e2720, nfs::race::HasBoth_5e2720);
NFS_DIAGNOSTIC_CODE(0x005e2720, nfs::race::HasBoth_5e2720);
