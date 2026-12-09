#include "game/egami/shape_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/egami/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::egami {
unsigned NFS_THISCALL PayloadEnd(void* self);
void NFS_THISCALL CopyElement_7eb430(void* self, void* other);
}  // namespace nfs::egami



// Bodies of EA library unit 13 that have no file of their own yet.

namespace nfs::egami {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007EB4A0, 83 bytes. Clones an element: allocates its payload size
// (0x007EBAB0, thiscall) under the name 0x008C1C7C, alignment 0x10/0x20,
// the tag given and file 0x008C1C30 line 0x94 (0x007E9430, cdecl, seven
// words), copies self into it (0x007EB430, thiscall `ret 0x4`), sets bit
// 10 of its flags, clears +0x4 and answers it. Thiscall, `ret 0x4`.
using Clone7eb4a0SizeFn = unsigned NFS_THISCALL(void* self);
using Clone7eb4a0CopyFn = void NFS_THISCALL(void* self, void* other);

void* NFS_THISCALL Clone_7eb4a0(void* self, unsigned tag) {
    const unsigned size =
        ::nfs::Named<Clone7eb4a0SizeFn>(&::nfs::egami::PayloadEnd)(self);
    void* const copy = ::nfs::egami::ShapeMemory::Allocate(
        reinterpret_cast<const char*>(NFS_AT(rdata_008C1C7C)), size, 0x10u, 0x20u, tag,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C1C30)), 0x94u);
    ::nfs::Named<Clone7eb4a0CopyFn>(&::nfs::egami::CopyElement_7eb430)(self, copy);
    At<unsigned>(copy, 0x0) = (At<unsigned>(copy, 0x0) & ~0x400u) | 0x400u;
    At<unsigned>(copy, 0x4) = 0;
    return copy;
}

}  // namespace nfs::egami

NFS_BIND_CODE(0x007eb4a0, nfs::egami::Clone_7eb4a0);
NFS_DIAGNOSTIC_CODE(0x007eb4a0, nfs::egami::Clone_7eb4a0);
