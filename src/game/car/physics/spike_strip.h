#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// Native construction 6A4BA0 and its factory's 0x4C allocation prove this extent.
struct __attribute__((may_alias)) SpikeStrip {
    static void* NFS_THISCALL ConstructEntry(void*, void* parameters);
    static void NFS_THISCALL BehaviorChangedEntry(void*, const void* message);
    static void NFS_THISCALL SimulateEntry(void*, unsigned step);
    static void NFS_THISCALL ResetEntry(void*);
    static void NFS_THISCALL CollideEntry(void*, void* geometry, void* body, unsigned step);
    static void* NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned flags);
    static void* NFS_THISCALL DeleteFromSecondary(void*, unsigned flags);

    volatile unsigned primaryTable;
    unsigned char unk_04[4];
    volatile unsigned secondaryTable;
    unsigned char unk_0c[0x28];
    void* volatile behaviorOwner;
    unsigned char unk_38[0x10];
    void* volatile collisionController;

private:
    struct Construction;
    void BindCollisionController(void* bindings);
    void RefreshPlacement(void* body);
    void ProbeContacts(void* body, void* bounds, void* map,
                       const volatile unsigned* originalStep);
    static void SimulateIncoming(SpikeStrip*, const volatile unsigned* originalStep);
    struct CollisionArguments;
    struct WheelContacts;
    static void CollideIncoming(SpikeStrip*, volatile CollisionArguments*);
    static void* DeleteIncoming(SpikeStrip*, const volatile unsigned char*);
};

static_assert(offsetof(SpikeStrip, primaryTable) == 0);
static_assert(offsetof(SpikeStrip, secondaryTable) == 8);
static_assert(offsetof(SpikeStrip, behaviorOwner) == 0x34);
static_assert(offsetof(SpikeStrip, collisionController) == 0x48);
static_assert(sizeof(SpikeStrip) == 0x4c);

}  // namespace nfs::car
