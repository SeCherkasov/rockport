#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::anim {

// Existing Class895DF0 prefix, including only the proven descriptor/child
// publications. Its original other fields keep their established names.
// This prefix does not infer the allocation size or manager implementation.
struct ChildChannelGroup {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    void* definition;
    void** resolvedChildren;
    unsigned char field_14;
    unsigned char field_15;

    // Whole lifecycle entries. Destroy retains its physical EAX reply;
    // Delete reads only the late low flag byte and returns the full self.
    static void* NFS_THISCALL Construct(void* self);
    static unsigned NFS_THISCALL Destroy(void* self);
    static void* NFS_THISCALL Delete(void* self, unsigned flags);

    // Internal lifetime bridge: EDX records the conditional EDI home and
    // EAX carries the unmodified empty/last-array-release reply.
    static unsigned long long DestroyBody(unsigned frame, unsigned self,
                                           unsigned incomingEdi);

    // Physical EAX is the allocator/last child reply; no stack arguments.
    static unsigned NFS_THISCALL Resolve(void* self);
    // Original S4 is captured before the ESI home. Publication and final
    // clearing retain their order around the conditional EDI home, RET4.
    static unsigned NFS_THISCALL Rebind(void* self, void* definition);

    static unsigned ResolveBody(unsigned self, unsigned firstManager,
                                 unsigned heldVtable);
    static unsigned RetireBody(unsigned self, unsigned newDefinition);
};
static_assert(offsetof(ChildChannelGroup, field_0) == 0x00);
static_assert(offsetof(ChildChannelGroup, field_4) == 0x04);
static_assert(offsetof(ChildChannelGroup, field_8) == 0x08);
static_assert(offsetof(ChildChannelGroup, definition) == 0x0c);
static_assert(offsetof(ChildChannelGroup, resolvedChildren) == 0x10);
static_assert(offsetof(ChildChannelGroup, field_14) == 0x14);
static_assert(offsetof(ChildChannelGroup, field_15) == 0x15);

}  // namespace nfs::anim
