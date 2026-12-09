#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x008B2598, a flow built on
// Speech::SpeechFlow (speech_speechflow.h holds +0x04..+0x0C), as its
// methods read it. Offsets are from the body at 0x007009E0; the size is not
// known (no constructor read). The three-word records at +0x6C..+0x8C are
// filled by a loop and stay with the body.
// Further offsets are from the bodies at 0x0070F780.
struct Class_008B2598 {
    static void NFS_THISCALL Advance(void* self);

    unsigned field_0;
    unsigned char pad_4[0x4];
    void* field_8;
    unsigned field_c;
    unsigned char pad_10[0x18];
    unsigned field_28;
    unsigned field_2c;
    unsigned field_30;
    unsigned field_34;
    unsigned field_38;
    unsigned field_3c;
    unsigned field_40;
    unsigned field_44;
    unsigned char pad_48[0x4];
    unsigned field_4c;
    unsigned field_50;
    unsigned field_54;
    unsigned char field_58;
    unsigned char field_59;
    unsigned char pad_5a[0x6];
    unsigned field_60;
    unsigned field_64;
    unsigned field_68;
};
static_assert(offsetof(Class_008B2598, field_28) == 0x28);
static_assert(offsetof(Class_008B2598, field_2c) == 0x2c);
static_assert(offsetof(Class_008B2598, field_30) == 0x30);
static_assert(offsetof(Class_008B2598, field_34) == 0x34);
static_assert(offsetof(Class_008B2598, field_38) == 0x38);
static_assert(offsetof(Class_008B2598, field_3c) == 0x3c);
static_assert(offsetof(Class_008B2598, field_40) == 0x40);
static_assert(offsetof(Class_008B2598, field_44) == 0x44);
static_assert(offsetof(Class_008B2598, field_4c) == 0x4c);
static_assert(offsetof(Class_008B2598, field_50) == 0x50);
static_assert(offsetof(Class_008B2598, field_54) == 0x54);
static_assert(offsetof(Class_008B2598, field_58) == 0x58);
static_assert(offsetof(Class_008B2598, field_59) == 0x59);
static_assert(offsetof(Class_008B2598, field_60) == 0x60);
static_assert(offsetof(Class_008B2598, field_64) == 0x64);
static_assert(offsetof(Class_008B2598, field_68) == 0x68);
static_assert(offsetof(Class_008B2598, field_0) == 0x0);
static_assert(offsetof(Class_008B2598, field_8) == 0x8);
static_assert(offsetof(Class_008B2598, field_c) == 0xc);

}  // namespace nfs::audio
