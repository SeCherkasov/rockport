#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// Four physical words passed by value; the fourth word is carried, not read.
struct MomentPointWords { unsigned words[4]; };

// SFXObj_MomentStrm, as its methods read it. Offsets are from the bodies at
// 0x004E8070, 0x004F0BA0, 0x004F0CF0, 0x004F3FD0; the size is not known.
// Further fields are from the bodies at 0x004F73E0.
struct SFXObj_MomentStrm {
    unsigned field_0;
    unsigned field_4;
    unsigned char field_8;
    unsigned char pad_9[0x3];
    unsigned field_c;
    void* field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned short field_1c;
    unsigned char pad_1e[0x6];
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
    unsigned char field_30;
    unsigned char pad_31[0x3];
    unsigned char* field_34;
    unsigned field_38;
    int field_3c;
    unsigned char pad_40[0x500];
    void* field_540;
    unsigned field_544;
    unsigned char pad_548[0x8];
    unsigned field_550;
    float field_554;
    float field_558;
    unsigned char pad_55c[0x4];
    unsigned field_560;
    unsigned field_564;
    unsigned field_568;
    unsigned char pad_56c[0x4];
    unsigned field_570;
    unsigned field_574;
    unsigned field_578;
    unsigned char pad_57c[0x4];
    int field_580;
    void* field_584;
    unsigned char field_588;
    unsigned char pad_589[0x3];
    int field_58c;
    unsigned char field_590;

    static void* NFS_THISCALL Construct(void* self);
    static void NFS_THISCALL Destroy(void* self);
    static unsigned NFS_THISCALL ReceiveBreaker(SFXObj_MomentStrm* self, void* event);

    static unsigned NFS_THISCALL StartPlayback(SFXObj_MomentStrm* self,
        MomentPointWords point, unsigned name);
    static unsigned CompletePlayback();

    static unsigned char NFS_THISCALL ShouldPlay(SFXObj_MomentStrm* self,
        unsigned name, unsigned mode, float weight);
    static unsigned NFS_THISCALL ReceiveMoment(SFXObj_MomentStrm* self, void* message);
};
static_assert(offsetof(SFXObj_MomentStrm, field_0) == 0x0);
static_assert(offsetof(SFXObj_MomentStrm, field_4) == 0x4);
static_assert(offsetof(SFXObj_MomentStrm, field_8) == 0x8);
static_assert(offsetof(SFXObj_MomentStrm, field_c) == 0xc);
static_assert(offsetof(SFXObj_MomentStrm, field_10) == 0x10);
static_assert(offsetof(SFXObj_MomentStrm, field_14) == 0x14);
static_assert(offsetof(SFXObj_MomentStrm, field_18) == 0x18);
static_assert(offsetof(SFXObj_MomentStrm, field_1c) == 0x1c);
static_assert(offsetof(SFXObj_MomentStrm, field_24) == 0x24);
static_assert(offsetof(SFXObj_MomentStrm, field_28) == 0x28);
static_assert(offsetof(SFXObj_MomentStrm, field_2c) == 0x2c);
static_assert(offsetof(SFXObj_MomentStrm, field_30) == 0x30);
static_assert(offsetof(SFXObj_MomentStrm, field_34) == 0x34);
static_assert(offsetof(SFXObj_MomentStrm, field_38) == 0x38);
static_assert(offsetof(SFXObj_MomentStrm, field_3c) == 0x3c);
static_assert(offsetof(SFXObj_MomentStrm, field_540) == 0x540);
static_assert(offsetof(SFXObj_MomentStrm, field_544) == 0x544);
static_assert(offsetof(SFXObj_MomentStrm, field_550) == 0x550);
static_assert(offsetof(SFXObj_MomentStrm, field_554) == 0x554);
static_assert(offsetof(SFXObj_MomentStrm, field_558) == 0x558);
static_assert(offsetof(SFXObj_MomentStrm, field_560) == 0x560);
static_assert(offsetof(SFXObj_MomentStrm, field_564) == 0x564);
static_assert(offsetof(SFXObj_MomentStrm, field_568) == 0x568);
static_assert(offsetof(SFXObj_MomentStrm, field_570) == 0x570);
static_assert(offsetof(SFXObj_MomentStrm, field_574) == 0x574);
static_assert(offsetof(SFXObj_MomentStrm, field_578) == 0x578);
static_assert(offsetof(SFXObj_MomentStrm, field_580) == 0x580);
static_assert(offsetof(SFXObj_MomentStrm, field_584) == 0x584);
static_assert(offsetof(SFXObj_MomentStrm, field_588) == 0x588);
static_assert(offsetof(SFXObj_MomentStrm, field_58c) == 0x58c);
static_assert(offsetof(SFXObj_MomentStrm, field_590) == 0x590);

}  // namespace nfs::audio
