#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// RBVehicle, as its methods read it. Offsets are from the bodies at
// 0x0068BC80, 0x0068BD60, 0x0068BEF0, 0x0069AB00, 0x0069AB30, 0x0069AB90,
// 0x0069ABF0, 0x0069AF50, 0x0069AFD0, 0x0069B030, 0x006A7650, 0x006A77A0,
// 0x006B7AD0, 0x006B7CE0; factory/delete prove the full 0x194-byte extent.
// Unknown fields retain their physical names and original aliases.
// The fields at +0x138, +0x13C, +0x15C, +0x178, +0x17C are from the bodies
// at 0x0068BC80, 0x0069AB90, 0x006B7CE0.
struct __attribute__((may_alias)) RBVehicle {
    union { unsigned field_0; volatile unsigned primaryTable; };
    unsigned char pad_4[0x4];
    union { unsigned field_8; volatile unsigned interfaceTable_08; };
    unsigned char pad_c[0x1c];
    void* field_28;
    unsigned char pad_2c[0x4];
    void* field_30;
    void* field_34;
    unsigned char pad_38[0x10];
    union { unsigned field_48; volatile unsigned interfaceTable_48; };
    unsigned char pad_4c[0x4];
    union { unsigned field_50; volatile unsigned interfaceTable_50; };
    unsigned char pad_54[0x4];
    union { unsigned field_58; volatile unsigned interfaceTable_58; };
    unsigned char pad_5c[0x4];
    union { unsigned field_60; volatile unsigned interfaceTable_60; };
    union { unsigned field_64; volatile unsigned interfaceTable_64; };
    union { unsigned field_68; volatile unsigned interfaceTable_68; };
    unsigned char pad_6c[0xc];
    void* field_78;
    unsigned char pad_7c[0x8];
    void* field_84;
    unsigned char pad_88[0x64];
    void* field_ec;
    void* field_f0;
    unsigned char pad_f4[0x18];
    unsigned field_10c;
    unsigned char pad_110[0xc];
    unsigned field_11c;
    union {
        unsigned char pad_120[0x18];
        struct {
            unsigned char unknown_120[0x10];
            volatile unsigned listenerTable;
            void* volatile listenerRegistry;
        };
    };
    void* field_138;
    union { void* field_13c; void* volatile boundVehicleInterface; };
    union {
        unsigned char pad_140[0x18];
        struct { unsigned char attributeStream[0x14]; volatile unsigned unknown_154; };
    };
    unsigned field_158;
    int field_15c;
    union {
        float placementOffset[3];
        struct { float field_160; float field_164; float field_168; };
    };
    unsigned char pad_16c[0x4];
    union { unsigned char field_170; unsigned char objectCollisionsEnabled; };
    unsigned char pad_171[0x3];
    unsigned penetrationSourceWord;
    float field_178;
    float field_17c;
    union {
        unsigned char attributeInstance[0x14];
        struct {
            unsigned char pad_180[0x4];
            void* field_184;
            unsigned char* field_188;
            unsigned char unknown_18c[0x8];
        };
    };

    // Native68BEF0 holds the contact after slot20, then reuses true S4 as F32.
    const float* ChooseReaction(const float* contact);
    static const float* NFS_THISCALL ChooseReactionEntry(RBVehicle*, const float*)
        __attribute__((naked, noipa));

    static void NFS_THISCALL Simulate(RBVehicle* self, float step);
    static void NFS_THISCALL BeginFrameWithUprightPose(RBVehicle* self,
                                                       unsigned integrationWord);
    static unsigned NFS_THISCALL ModifyCollisionMoment(RBVehicle* self,
        unsigned unread, const void* contact, void* moment);

    static bool NFS_THISCALL CanCollideWithGround(RBVehicle* self);
    static void NFS_THISCALL EnableObjectCollisionsEntry(void*, unsigned)
        __attribute__((naked, noipa));
    static bool NFS_THISCALL ShouldSleep(RBVehicle* self);
    static bool NFS_THISCALL CanCollideWithWorld(RBVehicle* self);

    void RefreshBehaviorBinding(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingEntry(void* self, const void* message);

    void InstallInterfaceTables();
    void InitializeMotionState();
    void ResolveInterfaces(void* heldRegistry, const void* heldSettings);
    static void* ConstructIncoming(void* self, volatile unsigned* originalWords);
    static void* NFS_THISCALL ConstructEntry(void* self, void* owner, void* settings);
    static void NFS_THISCALL DestroyEntry(void* self);
    static void* CreateIncoming(volatile unsigned* originalWord);
    static void* CreateEntry(void** source);
    static void* DeleteIncoming(void* self, const volatile unsigned char* flags);
    static void* NFS_THISCALL DeleteEntry(void* self, unsigned flags);
    static void* NFS_THISCALL DeleteFrom08(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom48(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom50(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom58(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom68(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom130(void*, unsigned);

private:
    static const float* ChooseReactionIncoming(RBVehicle*, volatile unsigned*,
                                              volatile float*)
        __attribute__((noipa, force_align_arg_pointer));
    bool PassesGroundCollisionFlags();
    bool PassesWorldMotionGate();
    void AdvanceCountdown(const float& step);
    void UpdateIdleTime(const float& step);
    void* ResolveMotionBehaviorOwner();
    struct Lifetime;
    struct Construction;
    struct Destruction;
};
static_assert(offsetof(RBVehicle, field_0) == 0x0);
static_assert(offsetof(RBVehicle, field_8) == 0x8);
static_assert(offsetof(RBVehicle, field_28) == 0x28);
static_assert(offsetof(RBVehicle, field_30) == 0x30);
static_assert(offsetof(RBVehicle, field_34) == 0x34);
static_assert(offsetof(RBVehicle, field_48) == 0x48);
static_assert(offsetof(RBVehicle, field_50) == 0x50);
static_assert(offsetof(RBVehicle, field_58) == 0x58);
static_assert(offsetof(RBVehicle, field_60) == 0x60);
static_assert(offsetof(RBVehicle, field_64) == 0x64);
static_assert(offsetof(RBVehicle, field_68) == 0x68);
static_assert(offsetof(RBVehicle, field_78) == 0x78);
static_assert(offsetof(RBVehicle, field_84) == 0x84);
static_assert(offsetof(RBVehicle, field_ec) == 0xec);
static_assert(offsetof(RBVehicle, field_f0) == 0xf0);
static_assert(offsetof(RBVehicle, field_10c) == 0x10c);
static_assert(offsetof(RBVehicle, field_11c) == 0x11c);
static_assert(offsetof(RBVehicle, field_138) == 0x138);
static_assert(offsetof(RBVehicle, field_13c) == 0x13c);
static_assert(offsetof(RBVehicle, field_158) == 0x158);
static_assert(offsetof(RBVehicle, field_15c) == 0x15c);
static_assert(offsetof(RBVehicle, field_160) == 0x160);
static_assert(offsetof(RBVehicle, field_164) == 0x164);
static_assert(offsetof(RBVehicle, field_168) == 0x168);
static_assert(offsetof(RBVehicle, field_170) == 0x170);
static_assert(offsetof(RBVehicle, penetrationSourceWord) == 0x174);
static_assert(offsetof(RBVehicle, field_178) == 0x178);
static_assert(offsetof(RBVehicle, field_17c) == 0x17c);
static_assert(offsetof(RBVehicle, field_184) == 0x184);
static_assert(offsetof(RBVehicle, field_188) == 0x188);

static_assert(sizeof(RBVehicle) == 0x194);
static_assert(offsetof(RBVehicle, listenerTable) == 0x130);
static_assert(offsetof(RBVehicle, listenerRegistry) == 0x134);
static_assert(offsetof(RBVehicle, attributeStream) == 0x140);
static_assert(offsetof(RBVehicle, unknown_154) == 0x154);
static_assert(offsetof(RBVehicle, attributeInstance) == 0x180);

}  // namespace nfs::car
