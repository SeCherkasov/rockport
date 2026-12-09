#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::car {

// RBTrailer owns the nine body-interface tables installed by 6B8300/6B83F0.
// Factory 6B8440 and deleting entry 6B83C0 agree on the 0x194-byte extent.
struct RBTrailer {
    static void* NFS_THISCALL ConstructEntry(void* self, void** source, void* parameters);
    static void NFS_THISCALL DestroyEntry(void* self);
    static void* CreateEntry(void** source);
    static void* CreateIncoming(volatile unsigned* originalWord) __attribute__((noipa));
    static void* NFS_THISCALL DeleteEntry(void* self, unsigned flags);
    static void* DeleteIncoming(void* self, const volatile unsigned char* flags)
        __attribute__((noipa));
    static void* NFS_THISCALL DeleteFrom08(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom48(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom50(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom58(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom68(void*, unsigned);
    static void* NFS_THISCALL DeleteFrom130(void*, unsigned);

    unsigned volatile primaryTable;
    unsigned char unk_04[4];
    unsigned volatile interfaceTable_08;
    unsigned char unk_0c[0x3c];
    unsigned volatile interfaceTable_48;
    unsigned char unk_4c[4];
    unsigned volatile interfaceTable_50;
    unsigned char unk_54[4];
    unsigned volatile interfaceTable_58;
    unsigned char unk_5c[4];
    unsigned volatile interfaceTable_60;
    unsigned volatile interfaceTable_64;
    unsigned volatile interfaceTable_68;
    unsigned char unk_6c[0xc4];
    unsigned volatile interfaceTable_130;
    unsigned char unk_134[0x60];

private:
    void InstallInterfaceTables();
};
static_assert(offsetof(RBTrailer, primaryTable) == 0);
static_assert(offsetof(RBTrailer, interfaceTable_08) == 8);
static_assert(offsetof(RBTrailer, interfaceTable_48) == 0x48);
static_assert(offsetof(RBTrailer, interfaceTable_50) == 0x50);
static_assert(offsetof(RBTrailer, interfaceTable_58) == 0x58);
static_assert(offsetof(RBTrailer, interfaceTable_60) == 0x60);
static_assert(offsetof(RBTrailer, interfaceTable_64) == 0x64);
static_assert(offsetof(RBTrailer, interfaceTable_68) == 0x68);
static_assert(offsetof(RBTrailer, interfaceTable_130) == 0x130);
static_assert(sizeof(RBTrailer) == 0x194);

}  // namespace nfs::car
