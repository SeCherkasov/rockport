#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// CSTATEMGR_Base, as its methods read it. Offsets are from the bodies at
// 0x004D9600, 0x004D9680, 0x004E5970; the size is not known.
struct __attribute__((may_alias)) CSTATEMGR_Base {
    // Raw step bits; the native entry observes the original caller word late.
    static void UpdateParams(CSTATEMGR_Base*, unsigned) __attribute__((noipa));
    static void NFS_THISCALL UpdateParamsEntry(CSTATEMGR_Base*, unsigned)
        __attribute__((naked, noipa));
    unsigned char pad_0[0x4];
    float field_4;
    unsigned field_8;
    int field_c;
    void* field_10;
    unsigned field_14;
    unsigned char field_18;

private:
    static void UpdateParamsIncoming(CSTATEMGR_Base*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(CSTATEMGR_Base, field_4) == 0x4);
static_assert(offsetof(CSTATEMGR_Base, field_8) == 0x8);
static_assert(offsetof(CSTATEMGR_Base, field_c) == 0xc);
static_assert(offsetof(CSTATEMGR_Base, field_10) == 0x10);
static_assert(offsetof(CSTATEMGR_Base, field_14) == 0x14);
static_assert(offsetof(CSTATEMGR_Base, field_18) == 0x18);

}  // namespace nfs::audio
