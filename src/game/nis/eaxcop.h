#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::nis {

// EAXCop, as its methods read it. Offsets are from the bodies at
// 0x00718DF0, 0x00718E60, 0x00718EE0 and the other methods of its table at
// 0x008B1FA0 (constructor 0x00707900, which builds the base whose table is
// 0x008B1D98 first); the table at 0x008B2278 belongs to a class built on
// this one by 0x0070D680, which adds no field. The size is not known (no
// allocation site read). The words at +0x1C..+0x30, +0x40 and +0x68..+0x70
// are written as integers and read as floats, so they stay with the bodies.
// Further offsets are from the bodies at 0x0070D680.
struct EAXCop {
    static void NFS_THISCALL SetPursuit(EAXCop* self, unsigned char on);
    unsigned ReportSpeedMilestone();
    static unsigned NFS_THISCALL ReportSpeedMilestoneEntry(EAXCop*)
        __attribute__((noipa, force_align_arg_pointer));
    unsigned field_0;
    unsigned char pad_4[0x8];
    unsigned field_c;
    unsigned char pad_10[0x4];
    unsigned field_14;
    unsigned field_18;
    unsigned char pad_1c[0x18];
    unsigned char field_34;
    unsigned char field_35;
    unsigned char field_36;
    unsigned char pad_37[0x1];
    int field_38;
    unsigned char field_3c;
    unsigned char field_3d;
    unsigned char field_3e;
    unsigned char pad_3f[0x5];
    unsigned field_44;
    int field_48;
    unsigned field_4c;
    unsigned field_50;
    unsigned field_54;
    unsigned field_58;
    unsigned field_5c;
    unsigned char pad_60[0x4];
    unsigned field_64;
    unsigned char positionWords[0xc];
private:
    void AnnouncePursuitEntry(void* ai);
    void AnnouncePursuitExit(void* ai);
};
static_assert(offsetof(EAXCop, field_c) == 0xc);
static_assert(offsetof(EAXCop, field_14) == 0x14);
static_assert(offsetof(EAXCop, field_18) == 0x18);
static_assert(offsetof(EAXCop, field_34) == 0x34);
static_assert(offsetof(EAXCop, field_35) == 0x35);
static_assert(offsetof(EAXCop, field_36) == 0x36);
static_assert(offsetof(EAXCop, field_38) == 0x38);
static_assert(offsetof(EAXCop, field_3c) == 0x3c);
static_assert(offsetof(EAXCop, field_3d) == 0x3d);
static_assert(offsetof(EAXCop, field_3e) == 0x3e);
static_assert(offsetof(EAXCop, field_44) == 0x44);
static_assert(offsetof(EAXCop, field_48) == 0x48);
static_assert(offsetof(EAXCop, field_4c) == 0x4c);
static_assert(offsetof(EAXCop, field_50) == 0x50);
static_assert(offsetof(EAXCop, field_54) == 0x54);
static_assert(offsetof(EAXCop, field_58) == 0x58);
static_assert(offsetof(EAXCop, field_5c) == 0x5c);
static_assert(offsetof(EAXCop, field_64) == 0x64);
static_assert(offsetof(EAXCop, positionWords) == 0x68);
static_assert(offsetof(EAXCop, field_0) == 0x0);

}  // namespace nfs::nis
