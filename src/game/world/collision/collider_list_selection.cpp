#include "game/world/collision/wcollider.h"
#include "core/hook.h"
#include "core/original.h"

// Accepted list contracts; their storage algorithms remain unchanged.
namespace nfs::sweep13 {
void NFS_THISCALL WCollisionTriList_clear_all(void* self);
}
namespace nfs::world {
void NFS_THISCALL ResizeZero_781f70(void* self, unsigned wanted);

namespace {
using ResizeList = void NFS_THISCALL(void* list, unsigned count, unsigned value);
}

void WCollider::ClearPrimaryCollisionLists() {
    CodeAt<ResizeList>(0x00780ba0u)(pad_3c, 0u, 0u);
    nfs::sweep13::WCollisionTriList_clear_all(pad_5c);
}

void WCollider::ClearSecondaryCollisionList() {
    ResizeZero_781f70(pad_4c, 0u);
}

void WCollider::ClearTrailingCollisionList() {
    CodeAt<ResizeList>(0x00780a20u)(pad_70, 0u, 0u);
}

void WCollider::ClearSelectedLists(unsigned char flags) {
    // 782AB0 samples the incoming byte once and retains it across every call.
    // In particular, clearing the primary list does not resample the mask.
    if ((flags & 0x8u) != 0u) ClearPrimaryCollisionLists();
    if ((flags & 0x4u) != 0u) ClearSecondaryCollisionList();
    if ((flags & 0x10u) != 0u) ClearTrailingCollisionList();
}

struct ColliderListSelectionEntries {
    static void NFS_THISCALL Clear(void* self, unsigned char flags);
};

// Native entry: ECX is held self, only the original S+4 byte is consumed,
// and RET4 discards the whole physical argument word. No EAX result is used.
__attribute__((noinline, force_align_arg_pointer))
void NFS_THISCALL ColliderListSelectionEntries::Clear(void* self, unsigned char flags) {
    static_cast<WCollider*>(self)->ClearSelectedLists(flags);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00782ab0, nfs::world::ColliderListSelectionEntries::Clear);
NFS_DIAGNOSTIC_CODE(0x00782ab0, nfs::world::ColliderListSelectionEntries::Clear);
