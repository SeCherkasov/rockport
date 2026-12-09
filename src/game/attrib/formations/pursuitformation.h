#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::attrib {

// Shared formation prefix from 0x0043F120 and 0x00438190.
struct __attribute__((may_alias)) PursuitFormation {
    void Destroy();
    static void NFS_THISCALL DestroyEntry(PursuitFormation* self);
    static PursuitFormation* NFS_THISCALL Delete(PursuitFormation* self, unsigned flags)
        __attribute__((naked, noipa));
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned char field_c;
    unsigned char pad_d[0x7];
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
};

static_assert(offsetof(PursuitFormation, field_0) == 0x0);
static_assert(offsetof(PursuitFormation, field_4) == 0x4);
static_assert(offsetof(PursuitFormation, field_8) == 0x8);
static_assert(offsetof(PursuitFormation, field_c) == 0xc);
static_assert(offsetof(PursuitFormation, field_14) == 0x14);
static_assert(offsetof(PursuitFormation, field_18) == 0x18);
static_assert(offsetof(PursuitFormation, field_1c) == 0x1c);
static_assert(sizeof(PursuitFormation) == 0x20);

}  // namespace nfs::attrib
