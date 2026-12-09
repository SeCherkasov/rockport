#include "core/field.h"
#include "game/stl/algorithms/fillrecords.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// UninitializedFill, zWorld2.obj.

namespace nfs::world {
// 0x0077C810, 42 bytes. The same for elements of 0x28 bytes (0x00772610,
// cdecl, five words pushed, three read): the end is dest + count * 0x28.
// thiscall on the allocator, `ret 0xC`.

void* NFS_THISCALL UninitializedFill_77c810(void* self, void* dest,
                                            unsigned count,
                                            const void* value) {
    static_cast<void>(self);
    ::nfs::stl::FillTenWordRecords(dest, count, value);
    return static_cast<unsigned char*>(dest) + count * 0x28;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x0077C840, 44 bytes. Fills count elements of 0x30 bytes from dest with
// copies of value (0x00772640, cdecl; the original pushes five words --
// dest, count, value, this, value -- of which the callee reads three) and
// answers the end, dest + count * 0x30. thiscall on the allocator, `ret
// 0xC`.

void* NFS_THISCALL UninitializedFill_77c840(void* self, void* dest,
                                            unsigned count,
                                            const void* value) {
    static_cast<void>(self);
    ::nfs::stl::FillTwelveWordRecords(dest, count, value);
    return static_cast<unsigned char*>(dest) + count * 0x30;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0077c810, nfs::world::UninitializedFill_77c810);
NFS_DIAGNOSTIC_CODE(0x0077c810, nfs::world::UninitializedFill_77c810);
NFS_BIND_CODE(0x0077c840, nfs::world::UninitializedFill_77c840);
NFS_DIAGNOSTIC_CODE(0x0077c840, nfs::world::UninitializedFill_77c840);
