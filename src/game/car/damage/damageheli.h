#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// DamageHeli, as its methods read it. Offsets are from the bodies at
// 0x006B9D00; factory 0x006BAEA0 allocates exactly 0xC0 bytes.
// Further offsets (+0x78) are from the body at 0x0068CDB0.
struct DamageHeli {
    union { unsigned field_0; volatile unsigned primaryTable; };
    unsigned char pad_4[0x4];
    union { unsigned field_8; volatile unsigned interfaceTable08; };
    unsigned char pad_c[0x40];
    union { unsigned field_4c; volatile unsigned damageListenerTable; };
    unsigned char pad_50[0x4];
    union { unsigned field_54; volatile unsigned collisionListenerTable; };
    union { unsigned field_58; volatile unsigned eventListenerTable; };
    unsigned char pad_5c[0x4];
    union { unsigned field_60; volatile unsigned sequencerListenerTable; };
    unsigned char pad_64[0x14];
    void* field_78;
    unsigned char pad_7c[0x3c];
    union { unsigned field_b8; volatile unsigned unk_b8; };
    union { unsigned field_bc; volatile unsigned unk_bc; };

    static void* NFS_THISCALL ConstructEntry(void* self, void* source, void* scratch);
    static void* ConstructIncoming(void* self, volatile unsigned* originalWords);
    static void NFS_THISCALL DestroyEntry(void* self);
    static void* CreateEntry(void** source);
    static void* CreateIncoming(volatile unsigned* originalWord);
    static void* NFS_THISCALL DeleteEntry(void* self, unsigned flags);
    static void* DeleteIncoming(void* self, const volatile unsigned char* flags);
    static void* NFS_THISCALL DeleteFrom08(void* self, unsigned flags);
    static void* NFS_THISCALL DeleteFrom4C(void* self, unsigned flags);
    static void* NFS_THISCALL DeleteFrom58(void* self, unsigned flags);
    static void* NFS_THISCALL DeleteFrom60(void* self, unsigned flags);

private:
    struct Creation;
    void InstallInterfaceTables();
};

static_assert(offsetof(DamageHeli, field_0) == 0x0);
static_assert(offsetof(DamageHeli, field_8) == 0x8);
static_assert(offsetof(DamageHeli, field_4c) == 0x4c);
static_assert(offsetof(DamageHeli, field_54) == 0x54);
static_assert(offsetof(DamageHeli, field_58) == 0x58);
static_assert(offsetof(DamageHeli, field_60) == 0x60);
static_assert(offsetof(DamageHeli, field_78) == 0x78);
static_assert(offsetof(DamageHeli, field_b8) == 0xb8);
static_assert(offsetof(DamageHeli, field_bc) == 0xbc);

static_assert(sizeof(DamageHeli) == 0xc0);

}  // namespace nfs::car
