#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

// WTriggerManager, as its methods read it. Offsets are from the bodies at
// 0x0077CE50, 0x007817B0, 0x00781840, 0x00781A00, 0x00781BF0, 0x00781C90,
// 0x00784C50; the size is not known (no allocation site read).
struct WTriggerManager {
    unsigned char field_0;
    unsigned char pad_1[0x3];
    union { int field_4; int updatePhase; };
    union { void* field_8; void* pendingExits; };
    unsigned short field_c;

    void UpdateEncoded(unsigned stepBits);
    void ClearPendingExits();
    void SubmitForFire(void* trigger, unsigned key);
    void RemoveReferences(void* trigger);
    static bool NFS_THISCALL CheckRigidBody(
        WTriggerManager*, void* body, void* trigger, float step);
    static bool NFS_THISCALL CheckSimpleBody(
        WTriggerManager*, void* body, void* trigger, float step);
    static unsigned NFS_THISCALL ProcessRigidBody(
        WTriggerManager*, void* body, float step);
    static unsigned NFS_THISCALL ProcessSimpleBody(
        WTriggerManager*, void* body, float step);

private:
    friend struct TriggerManagerEntries;
    friend struct TriggerLifecycleEntries;
    struct BodyArguments;
    struct BodyPass;
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        ProcessBody(WTriggerManager*, volatile BodyArguments*, bool simple);
    void SubmitArguments(void* const& trigger, const unsigned& key);
    void RemoveReferencesArgument(void*& trigger);
    void UpdateArgument(const unsigned& stepBits);
    void ProcessBodies(const unsigned& stepBits);
    void ProcessPendingExits(const unsigned& stepBits, void* initialTree);
};

static_assert(offsetof(WTriggerManager, field_0) == 0x0);
static_assert(offsetof(WTriggerManager, field_4) == 0x4);
static_assert(offsetof(WTriggerManager, field_8) == 0x8);
static_assert(offsetof(WTriggerManager, field_c) == 0xc);

}  // namespace nfs::world
