#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// CARSFX_SingleGinsuEng, as its methods read it. Offsets are from the bodies
// at 0x004EE820; the size is not known (no constructor read).
// +0x14, +0x18 and +0x2C are from 0x004E8930, slot 6 of the table 0x008995C8
// that the factory in carsfxsingleginsueng.cpp plants at +0x00.
struct __attribute__((may_alias)) CARSFX_SingleGinsuEng {
    unsigned char pad_0[0x10];
    void* field_10;
    void* field_14;
    void* field_18;
    unsigned char pad_1c[0x10];
    unsigned field_2c;
    unsigned char pad_30[0xc];
    float field_3c;
    void* field_40;
    void* field_44;
    unsigned char pad_48[0x4];
    unsigned char field_4c;
    unsigned char pad_4d[0xb];
    void* field_58;
    unsigned char pad_5c[0xc];
    void* field_68;
    unsigned char pad_6c[0x1c];
    int field_88;

    // Post the two borrowed engine-record keys, returning the second handle.
    static void* NFS_THISCALL PostEngineRecordPair(CARSFX_SingleGinsuEng* self)
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")));
};
static_assert(offsetof(CARSFX_SingleGinsuEng, field_10) == 0x10);
static_assert(offsetof(CARSFX_SingleGinsuEng, field_14) == 0x14);
static_assert(offsetof(CARSFX_SingleGinsuEng, field_18) == 0x18);
static_assert(offsetof(CARSFX_SingleGinsuEng, field_2c) == 0x2c);
static_assert(offsetof(CARSFX_SingleGinsuEng, field_3c) == 0x3c);
static_assert(offsetof(CARSFX_SingleGinsuEng, field_40) == 0x40);
static_assert(offsetof(CARSFX_SingleGinsuEng, field_44) == 0x44);
static_assert(offsetof(CARSFX_SingleGinsuEng, field_4c) == 0x4c);
static_assert(offsetof(CARSFX_SingleGinsuEng, field_58) == 0x58);
static_assert(offsetof(CARSFX_SingleGinsuEng, field_68) == 0x68);
static_assert(offsetof(CARSFX_SingleGinsuEng, field_88) == 0x88);

}  // namespace nfs::audio
