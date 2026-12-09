#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL MergeSort_45d490(void* self, int (*order)(void*, void*));
}  // namespace nfs::stl



// SortPass, zBWare.obj.

namespace nfs::stl {
// 0x00462830, 92 bytes. One pass over a circular list (head is this, +0x0
// next, +0x4 prev): for each adjacent pair the order callback (cdecl,
// (earlier, later)) is asked, and on 0 the later node is unlinked and put
// back in front of the earlier one; the walk stops at the head. When
// anything moved, the list is sorted in full (0x0045D490, thiscall,
// `ret 0x4`, with the same callback). No caller reads eax. Thiscall, one
// stack word, `ret 0x4`.
void NFS_THISCALL SortPass_462830(void* self, int (*order)(void*, void*)) {
    using SortFn = void NFS_THISCALL(void* self, int (*order)(void*, void*));
    void** const head = static_cast<void**>(self);
    void** earlier = static_cast<void**>(head[0]);
    void** later = static_cast<void**>(earlier[0]);
    int moved = 0;
    if (earlier == head) {
        return;
    }
    do {
        if (later == head) {
            break;
        }
        if (order(earlier, later) == 0) {
            void** const next = static_cast<void**>(later[0]);
            void** const back = static_cast<void**>(later[1]);
            back[0] = next;
            next[1] = back;
            void** const before = static_cast<void**>(earlier[1]);
            before[0] = later;
            earlier[1] = later;
            later[1] = before;
            later[0] = earlier;
            later = static_cast<void**>(earlier[0]);
            ++moved;
        } else {
            earlier = later;
            later = static_cast<void**>(later[0]);
        }
    } while (earlier != head);
    if (moved != 0) {
        ::nfs::Named<SortFn>(&::nfs::stl::MergeSort_45d490)(self, order);
    }
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00462830, nfs::stl::SortPass_462830);
NFS_DIAGNOSTIC_CODE(0x00462830, nfs::stl::SortPass_462830);
