#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::car {

// RBRemote owns the nine interface tables installed by 6B8650/6B8730.
// Factory 6B97F0 and deleting entry 6B98F0 prove the 0x194-byte extent.
struct RBRemote {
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

    union { unsigned field_0; unsigned volatile primaryTable; };
    unsigned char pad_4[0x4];
    union { unsigned field_8; unsigned volatile interfaceTable_08; };
    unsigned char pad_c[0x3c];
    union { unsigned field_48; unsigned volatile interfaceTable_48; };
    unsigned char pad_4c[0x4];
    union { unsigned field_50; unsigned volatile interfaceTable_50; };
    unsigned char pad_54[0x4];
    union { unsigned field_58; unsigned volatile interfaceTable_58; };
    unsigned char pad_5c[0x4];
    union { unsigned field_60; unsigned volatile interfaceTable_60; };
    union { unsigned field_64; unsigned volatile interfaceTable_64; };
    union { unsigned field_68; unsigned volatile interfaceTable_68; };
    unsigned char pad_6c[0xc4];
    union { unsigned field_130; unsigned volatile interfaceTable_130; };
    unsigned char unk_134[0x60];

private:
    void InstallInterfaceTables();
};
static_assert(offsetof(RBRemote, field_0) == 0x0);
static_assert(offsetof(RBRemote, field_8) == 0x8);
static_assert(offsetof(RBRemote, field_48) == 0x48);
static_assert(offsetof(RBRemote, field_50) == 0x50);
static_assert(offsetof(RBRemote, field_58) == 0x58);
static_assert(offsetof(RBRemote, field_60) == 0x60);
static_assert(offsetof(RBRemote, field_64) == 0x64);
static_assert(offsetof(RBRemote, field_68) == 0x68);
static_assert(offsetof(RBRemote, field_130) == 0x130);

static_assert(sizeof(RBRemote) == 0x194);

}  // namespace nfs::car
