#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// CSTATE_Base, as its methods read it. Offsets are from the bodies at
// 0x004D8EF0, 0x004D9010, 0x004D9150, 0x004D92A0, 0x004D92D0, 0x004EB8E0; the
// size is not known (no constructor read).
struct __attribute__((may_alias)) CSTATE_Base {
    static void* NFS_THISCALL FindControl(CSTATE_Base*, int id)
        __attribute__((noipa, force_align_arg_pointer));
    static void* NFS_THISCALL FindByKind(CSTATE_Base*, int kind)
        __attribute__((noipa, force_align_arg_pointer));
    static void* NFS_THISCALL AddControl(CSTATE_Base*, int id)
        __attribute__((noipa, force_align_arg_pointer));

    unsigned char pad_0[0xc];
    void* field_c;
    void* field_10;
    unsigned char pad_14[0xc];
    void* field_20;
    void* field_24;
    unsigned char pad_28[0x8];
    int field_30;
};

static_assert(offsetof(CSTATE_Base, field_c) == 0xc);
static_assert(offsetof(CSTATE_Base, field_10) == 0x10);
static_assert(offsetof(CSTATE_Base, field_20) == 0x20);
static_assert(offsetof(CSTATE_Base, field_24) == 0x24);
static_assert(offsetof(CSTATE_Base, field_30) == 0x30);

}  // namespace nfs::audio
