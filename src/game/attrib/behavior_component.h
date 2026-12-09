#pragma once

#include "game/attrib/legacy/behavior.h"

namespace nfs::attrib {
// This component adds one owner-registry binding to the observed Behavior base.
struct __attribute__((may_alias)) BehaviorComponent {
    Behavior behavior;
    void* volatile ownerInterface;

    static void* NFS_THISCALL ConstructEntry(void*, void*, void*);
    static void* ConstructIncoming(void*, volatile unsigned* arguments);
    // Release the Behavior base, then optionally return the 0x4c-byte pool block.
    static BehaviorComponent* NFS_THISCALL DeletePooled(BehaviorComponent* self, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
    // Borrow the original caller's flag byte through the entire destruction.
    static BehaviorComponent* ReleasePooled(BehaviorComponent* self, const volatile unsigned char& flags)
        __attribute__((noipa, force_align_arg_pointer));

private:
    struct Construction;
};
static_assert(sizeof(Behavior) == 0x48);
static_assert(offsetof(BehaviorComponent, ownerInterface) == 0x48);
static_assert(sizeof(BehaviorComponent) == 0x4c);
}  // namespace nfs::attrib
