#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::car {

// RBTractor, as its methods read it. Offsets and types are from the bodies
// at 0x0068C040, 0x0069B100, 0x0069B370, 0x0069B3D0, 0x0069B430,
// 0x006A77D0, 0x006B8060. Factory/Delete agree on the 0x1D0-byte extent.
struct RBTractor {
    static const char* NativeTypeName();
    static void* NFS_THISCALL ConstructEntry(void*, void**, void*);
    static void* ConstructIncoming(void*, volatile unsigned*) __attribute__((noipa));
    static void NFS_THISCALL DestroyEntry(void*);
    static void* CreateEntry(void**);
    static void* CreateIncoming(volatile unsigned*) __attribute__((noipa));
    static void* NFS_THISCALL DeleteEntry(void*, unsigned);
    static void* DeleteIncoming(void*, const volatile unsigned char*) __attribute__((noipa));
    static void* NFS_THISCALL DeleteFrom08(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom48(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom50(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom58(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom68(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom130(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom194(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom19C(void*, unsigned);
    // SetHitch receives the embedded +0x194 interface; placement receives the
    // existing +0x48 body interface used by RigidBody placement.
    static void NFS_THISCALL SetHitchEntry(void* secondary, unsigned attach);
    static void SetHitchIncoming(void* secondary, volatile unsigned* originalWord)
        __attribute__((noipa));
    static void NFS_THISCALL PlaceObjectEntry(void* self, void* subject,
                                             const unsigned* transform);

    union { unsigned field_0; unsigned volatile primaryTable; };
    unsigned char pad_4[0x4];
    union { unsigned field_8; unsigned volatile interfaceTable_08; };
    unsigned char pad_c[0x4];
    void* field_10;
    unsigned char pad_14[0x4];
    void* field_18;
    unsigned char field_1c;
    unsigned char pad_1d[0x17];
    union { void* field_34; void* volatile bodyInterface; };
    unsigned char pad_38[0x10];
    union { unsigned field_48; unsigned volatile interfaceTable_48; };
    unsigned char pad_4c[0x4];
    union { unsigned field_50; unsigned volatile interfaceTable_50; };
    unsigned char pad_54[0x4];
    union { unsigned field_58; unsigned volatile interfaceTable_58; };
    unsigned char pad_5c[0x4];
    union { unsigned field_60; unsigned volatile interfaceTable_60; };
    union { unsigned field_64; unsigned volatile interfaceTable_64; };
    union { unsigned field_68; unsigned volatile interfaceTable_68; };
    unsigned char pad_6c[0xc];
    union { void** field_78; void** volatile bodyStateCell; };
    unsigned char pad_7c[0x90];
    unsigned field_10c;
    unsigned char pad_110[0x20];
    union { unsigned field_130; unsigned volatile interfaceTable_130; };
    unsigned char pad_134[0x4];
    union { void* field_138; void* volatile instanceInterface; };
    void* field_13c;
    unsigned char pad_140[0x1c];
    void* field_15c;
    unsigned char pad_160[0x10];
    unsigned char field_170;
    unsigned char pad_171[0x23];
    unsigned volatile hitchTable;
    void* volatile hitchRegistry;
    unsigned volatile cacheTable;
    void* volatile cacheRegistry;
    union { void* field_1a4; void* volatile trailerInterface; };
    union { void* field_1a8; void* volatile ownerInterface; };
    union { unsigned field_1ac; unsigned volatile hitchTask; };
    union { unsigned char field_1b0; unsigned char volatile articulationActive; };
    unsigned char pad_1b1[0x3];
    union { unsigned field_1b4; unsigned volatile ownerAnchorX; };
    union { unsigned field_1b8; unsigned volatile ownerAnchorY; };
    union { unsigned field_1bc; unsigned volatile ownerAnchorZ; };
    union { unsigned field_1c0; unsigned volatile trailerAnchorX; };
    union { unsigned field_1c4; unsigned volatile trailerAnchorY; };
    union { unsigned field_1c8; unsigned volatile trailerAnchorZ; };
    float field_1cc;

private:
    struct Lifetime;
    struct Construction;
    struct Destruction;
    void InstallInterfaceTables();
    void InitializeHitchStorage();
    void CreateConfiguredTrailer(volatile unsigned* originalWords);
};

static_assert(sizeof(RBTractor) == 0x1d0);
static_assert(offsetof(RBTractor, hitchTable) == 0x194);
static_assert(offsetof(RBTractor, hitchRegistry) == 0x198);
static_assert(offsetof(RBTractor, cacheTable) == 0x19c);
static_assert(offsetof(RBTractor, cacheRegistry) == 0x1a0);
static_assert(offsetof(RBTractor, field_0) == 0x0);
static_assert(offsetof(RBTractor, field_8) == 0x8);
static_assert(offsetof(RBTractor, field_10) == 0x10);
static_assert(offsetof(RBTractor, field_18) == 0x18);
static_assert(offsetof(RBTractor, field_1c) == 0x1c);
static_assert(offsetof(RBTractor, field_34) == 0x34);
static_assert(offsetof(RBTractor, field_48) == 0x48);
static_assert(offsetof(RBTractor, field_50) == 0x50);
static_assert(offsetof(RBTractor, field_58) == 0x58);
static_assert(offsetof(RBTractor, field_60) == 0x60);
static_assert(offsetof(RBTractor, field_64) == 0x64);
static_assert(offsetof(RBTractor, field_68) == 0x68);
static_assert(offsetof(RBTractor, field_78) == 0x78);
static_assert(offsetof(RBTractor, field_10c) == 0x10c);
static_assert(offsetof(RBTractor, field_130) == 0x130);
static_assert(offsetof(RBTractor, field_138) == 0x138);
static_assert(offsetof(RBTractor, field_13c) == 0x13c);
static_assert(offsetof(RBTractor, field_15c) == 0x15c);
static_assert(offsetof(RBTractor, field_170) == 0x170);
static_assert(offsetof(RBTractor, field_1a4) == 0x1a4);
static_assert(offsetof(RBTractor, field_1a8) == 0x1a8);
static_assert(offsetof(RBTractor, field_1ac) == 0x1ac);
static_assert(offsetof(RBTractor, field_1b0) == 0x1b0);
static_assert(offsetof(RBTractor, field_1b4) == 0x1b4);
static_assert(offsetof(RBTractor, field_1b8) == 0x1b8);
static_assert(offsetof(RBTractor, field_1bc) == 0x1bc);
static_assert(offsetof(RBTractor, field_1c0) == 0x1c0);
static_assert(offsetof(RBTractor, field_1c4) == 0x1c4);
static_assert(offsetof(RBTractor, field_1c8) == 0x1c8);
static_assert(offsetof(RBTractor, field_1cc) == 0x1cc);

}  // namespace nfs::car
