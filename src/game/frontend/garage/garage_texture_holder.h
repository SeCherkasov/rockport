#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// Existing GarageScreen+6C member; this prefix is not a separate allocation-size claim.
struct __attribute__((may_alias)) GarageTextureHolder {
    volatile unsigned table;
    volatile unsigned word4;
    volatile unsigned word8;
    volatile unsigned port;
    volatile unsigned handle;
    const char* volatile package;
    volatile unsigned char flag18;
    unsigned char unk19[3];

    GarageTextureHolder* Initialize(const char* package, unsigned port);
    void Destroy();
    GarageTextureHolder* __attribute__((noipa)) Delete(const volatile unsigned char* flags);

    static GarageTextureHolder* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ConstructStorage(GarageTextureHolder* self, const char* package, unsigned port);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DestroyStorage(GarageTextureHolder* self);
    static GarageTextureHolder* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DeleteStorage(GarageTextureHolder* self, unsigned flags);
};
static_assert(sizeof(GarageTextureHolder) == 0x1c);
static_assert(offsetof(GarageTextureHolder, port) == 0xc);
static_assert(offsetof(GarageTextureHolder, handle) == 0x10);
static_assert(offsetof(GarageTextureHolder, package) == 0x14);
static_assert(offsetof(GarageTextureHolder, flag18) == 0x18);

}  // namespace nfs::frontend
