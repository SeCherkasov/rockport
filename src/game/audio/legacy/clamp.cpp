#include "core/hook.h"
#include "core/original.h"

// Two hundred and fifty-five clamping setters.
//
// Every one of them is the same three lines: refuse a negative, refuse
// anything above a ceiling of its own, store what is left. They sit in a
// stretch of the image between 0x004A0000 and 0x004D8700, which is the audio
// subsystem, and each belongs to a class the rest of which is not restored —
// so what they are named after is their own address, and what is recorded
// about them is the field they write and the ceiling they enforce.
//
// The ceilings are worth reading as a group: 1, 8, 0x10, 0x40, 0x64, 0x1F4,
// 0x3E8, 0x7D0, 0x1000, 0x10000 and so on. They are limits on counts and on
// fixed-point volumes, and a value that arrives too large is pinned rather
// than rejected.
//
// The comparison is signed on both sides, so this is a setter for a signed
// quantity even though most of what it guards is a count.

namespace nfs::audio {
namespace {

inline void Clamp(void* self, unsigned offset, int value, int limit) {
    if (value < 0) {
        value = 0;
    } else if (value > limit) {
        value = limit;
    }
    *reinterpret_cast<int*>(static_cast<unsigned char*>(self) + offset) = value;
}

}  // namespace

// 0x004AC440  +0x04, at most 0x7d0
void NFS_THISCALL SetClamped_4ac440(void* self, int value) {
    Clamp(self, 0x04, value, 0x7d0);
}

// 0x004AC470  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4ac470(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004AC4A0  +0x0c, at most 0x1fff
void NFS_THISCALL SetClamped_4ac4a0(void* self, int value) {
    Clamp(self, 0x0c, value, 0x1fff);
}

// 0x004AC4D0  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4ac4d0(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004AC5E0  +0x04, at most 0x7d0
void NFS_THISCALL SetClamped_4ac5e0(void* self, int value) {
    Clamp(self, 0x04, value, 0x7d0);
}

// 0x004AC610  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4ac610(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004AC640  +0x0c, at most 0x1fff
void NFS_THISCALL SetClamped_4ac640(void* self, int value) {
    Clamp(self, 0x0c, value, 0x1fff);
}

// 0x004AC670  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4ac670(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004AC7A0  +0x04, at most 0x1f4
void NFS_THISCALL SetClamped_4ac7a0(void* self, int value) {
    Clamp(self, 0x04, value, 0x1f4);
}

// 0x004AC7E0  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4ac7e0(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004AC810  +0x0c, at most 0x1fff
void NFS_THISCALL SetClamped_4ac810(void* self, int value) {
    Clamp(self, 0x0c, value, 0x1fff);
}

// 0x004AC840  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4ac840(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004ACA30  +0x04, at most 0x7fff
void NFS_THISCALL SetClamped_4aca30(void* self, int value) {
    Clamp(self, 0x04, value, 0x7fff);
}

// 0x004ACA90  +0x0c, at most 0x1
void NFS_THISCALL SetClamped_4aca90(void* self, int value) {
    Clamp(self, 0x0c, value, 0x1);
}

// 0x004ACAE0  +0x14, at most 0x7fff
void NFS_THISCALL SetClamped_4acae0(void* self, int value) {
    Clamp(self, 0x14, value, 0x7fff);
}

// 0x004ACB10  +0x18, at most 0xffff
void NFS_THISCALL SetClamped_4acb10(void* self, int value) {
    Clamp(self, 0x18, value, 0xffff);
}

// 0x004ACC60  +0x04, at most 0x7fff
void NFS_THISCALL SetClamped_4acc60(void* self, int value) {
    Clamp(self, 0x04, value, 0x7fff);
}

// 0x004ACCC0  +0x0c, at most 0x7fff
void NFS_THISCALL SetClamped_4accc0(void* self, int value) {
    Clamp(self, 0x0c, value, 0x7fff);
}

// 0x004ACCF0  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4accf0(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004ACDF0  +0x04, at most 0x7fff
void NFS_THISCALL SetClamped_4acdf0(void* self, int value) {
    Clamp(self, 0x04, value, 0x7fff);
}

// 0x004ACE20  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4ace20(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004ACE80  +0x10, at most 0x7fff
void NFS_THISCALL SetClamped_4ace80(void* self, int value) {
    Clamp(self, 0x10, value, 0x7fff);
}

// 0x004ACEB0  +0x14, at most 0x1
void NFS_THISCALL SetClamped_4aceb0(void* self, int value) {
    Clamp(self, 0x14, value, 0x1);
}

// 0x004AD690  +0x04, at most 0x10
void NFS_THISCALL SetClamped_4ad690(void* self, int value) {
    Clamp(self, 0x04, value, 0x10);
}

// 0x004AD6B0  +0x08, at most 0x3ff
void NFS_THISCALL SetClamped_4ad6b0(void* self, int value) {
    Clamp(self, 0x08, value, 0x3ff);
}

// 0x004AD6E0  +0x0c, at most 0x7fff
void NFS_THISCALL SetClamped_4ad6e0(void* self, int value) {
    Clamp(self, 0x0c, value, 0x7fff);
}

// 0x004AD710  +0x10, at most 0x2000
void NFS_THISCALL SetClamped_4ad710(void* self, int value) {
    Clamp(self, 0x10, value, 0x2000);
}

// 0x004AD740  +0x14, at most 0x10000
void NFS_THISCALL SetClamped_4ad740(void* self, int value) {
    Clamp(self, 0x14, value, 0x10000);
}

// 0x004AD770  +0x18, at most 0xfa0
void NFS_THISCALL SetClamped_4ad770(void* self, int value) {
    Clamp(self, 0x18, value, 0xfa0);
}

// 0x004AD7A0  +0x1c, at most 0x7fff
void NFS_THISCALL SetClamped_4ad7a0(void* self, int value) {
    Clamp(self, 0x1c, value, 0x7fff);
}

// 0x004AD7D0  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4ad7d0(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004AD800  +0x24, at most 0x61a8
void NFS_THISCALL SetClamped_4ad800(void* self, int value) {
    Clamp(self, 0x24, value, 0x61a8);
}

// 0x004AD830  +0x28, at most 0x61a8
void NFS_THISCALL SetClamped_4ad830(void* self, int value) {
    Clamp(self, 0x28, value, 0x61a8);
}

// 0x004ADA20  +0x04, at most 0x10
void NFS_THISCALL SetClamped_4ada20(void* self, int value) {
    Clamp(self, 0x04, value, 0x10);
}

// 0x004ADA40  +0x08, at most 0x3ff
void NFS_THISCALL SetClamped_4ada40(void* self, int value) {
    Clamp(self, 0x08, value, 0x3ff);
}

// 0x004ADA70  +0x0c, at most 0x7fff
void NFS_THISCALL SetClamped_4ada70(void* self, int value) {
    Clamp(self, 0x0c, value, 0x7fff);
}

// 0x004ADAA0  +0x10, at most 0x2000
void NFS_THISCALL SetClamped_4adaa0(void* self, int value) {
    Clamp(self, 0x10, value, 0x2000);
}

// 0x004ADAD0  +0x14, at most 0x10000
void NFS_THISCALL SetClamped_4adad0(void* self, int value) {
    Clamp(self, 0x14, value, 0x10000);
}

// 0x004ADB00  +0x18, at most 0xfa0
void NFS_THISCALL SetClamped_4adb00(void* self, int value) {
    Clamp(self, 0x18, value, 0xfa0);
}

// 0x004ADB30  +0x1c, at most 0x7fff
void NFS_THISCALL SetClamped_4adb30(void* self, int value) {
    Clamp(self, 0x1c, value, 0x7fff);
}

// 0x004ADB60  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4adb60(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004ADB90  +0x24, at most 0x61a8
void NFS_THISCALL SetClamped_4adb90(void* self, int value) {
    Clamp(self, 0x24, value, 0x61a8);
}

// 0x004ADBC0  +0x28, at most 0x61a8
void NFS_THISCALL SetClamped_4adbc0(void* self, int value) {
    Clamp(self, 0x28, value, 0x61a8);
}

// 0x004ADDB0  +0x04, at most 0x10
void NFS_THISCALL SetClamped_4addb0(void* self, int value) {
    Clamp(self, 0x04, value, 0x10);
}

// 0x004ADDD0  +0x08, at most 0x3ff
void NFS_THISCALL SetClamped_4addd0(void* self, int value) {
    Clamp(self, 0x08, value, 0x3ff);
}

// 0x004ADE00  +0x0c, at most 0x7fff
void NFS_THISCALL SetClamped_4ade00(void* self, int value) {
    Clamp(self, 0x0c, value, 0x7fff);
}

// 0x004ADE30  +0x10, at most 0x2000
void NFS_THISCALL SetClamped_4ade30(void* self, int value) {
    Clamp(self, 0x10, value, 0x2000);
}

// 0x004ADE60  +0x14, at most 0x10000
void NFS_THISCALL SetClamped_4ade60(void* self, int value) {
    Clamp(self, 0x14, value, 0x10000);
}

// 0x004ADE90  +0x18, at most 0xfa0
void NFS_THISCALL SetClamped_4ade90(void* self, int value) {
    Clamp(self, 0x18, value, 0xfa0);
}

// 0x004ADEC0  +0x1c, at most 0x7fff
void NFS_THISCALL SetClamped_4adec0(void* self, int value) {
    Clamp(self, 0x1c, value, 0x7fff);
}

// 0x004ADEF0  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4adef0(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004ADF20  +0x24, at most 0x61a8
void NFS_THISCALL SetClamped_4adf20(void* self, int value) {
    Clamp(self, 0x24, value, 0x61a8);
}

// 0x004ADF50  +0x28, at most 0x61a8
void NFS_THISCALL SetClamped_4adf50(void* self, int value) {
    Clamp(self, 0x28, value, 0x61a8);
}

// 0x004D2A70  +0x04, at most 0x63
void NFS_THISCALL SetClamped_4d2a70(void* self, int value) {
    Clamp(self, 0x04, value, 0x63);
}

// 0x004D2A90  +0x08, at most 0x2710
void NFS_THISCALL SetClamped_4d2a90(void* self, int value) {
    Clamp(self, 0x08, value, 0x2710);
}

// 0x004D2AC0  +0x0c, at most 0x400
void NFS_THISCALL SetClamped_4d2ac0(void* self, int value) {
    Clamp(self, 0x0c, value, 0x400);
}

// 0x004D2AF0  +0x10, at most 0x400
void NFS_THISCALL SetClamped_4d2af0(void* self, int value) {
    Clamp(self, 0x10, value, 0x400);
}

// 0x004D2B80  +0x1c, at most 0x400
void NFS_THISCALL SetClamped_4d2b80(void* self, int value) {
    Clamp(self, 0x1c, value, 0x400);
}

// 0x004D2BB0  +0x20, at most 0x400
void NFS_THISCALL SetClamped_4d2bb0(void* self, int value) {
    Clamp(self, 0x20, value, 0x400);
}

// 0x004D2BE0  +0x24, at most 0x400
void NFS_THISCALL SetClamped_4d2be0(void* self, int value) {
    Clamp(self, 0x24, value, 0x400);
}

// 0x004D2C10  +0x28, at most 0x400
void NFS_THISCALL SetClamped_4d2c10(void* self, int value) {
    Clamp(self, 0x28, value, 0x400);
}

// 0x004D2C40  +0x2c, at most 0x7fff
void NFS_THISCALL SetClamped_4d2c40(void* self, int value) {
    Clamp(self, 0x2c, value, 0x7fff);
}

// 0x004D2C70  +0x30, at most 0x1000
void NFS_THISCALL SetClamped_4d2c70(void* self, int value) {
    Clamp(self, 0x30, value, 0x1000);
}

// 0x004D2CA0  +0x34, at most 0x2
void NFS_THISCALL SetClamped_4d2ca0(void* self, int value) {
    Clamp(self, 0x34, value, 0x2);
}

// 0x004D2CF0  +0x3c, at most 0x7fff
void NFS_THISCALL SetClamped_4d2cf0(void* self, int value) {
    Clamp(self, 0x3c, value, 0x7fff);
}

// 0x004D2D20  +0x40, at most 0x10000
void NFS_THISCALL SetClamped_4d2d20(void* self, int value) {
    Clamp(self, 0x40, value, 0x10000);
}

// 0x004D2D80  +0x48, at most 0x400
void NFS_THISCALL SetClamped_4d2d80(void* self, int value) {
    Clamp(self, 0x48, value, 0x400);
}

// 0x004D2E40  +0x58, at most 0x61a8
void NFS_THISCALL SetClamped_4d2e40(void* self, int value) {
    Clamp(self, 0x58, value, 0x61a8);
}

// 0x004D2E70  +0x5c, at most 0x61a8
void NFS_THISCALL SetClamped_4d2e70(void* self, int value) {
    Clamp(self, 0x5c, value, 0x61a8);
}

// 0x004D2EA0  +0x60, at most 0x400
void NFS_THISCALL SetClamped_4d2ea0(void* self, int value) {
    Clamp(self, 0x60, value, 0x400);
}

// 0x004D2ED0  +0x64, at most 0x1
void NFS_THISCALL SetClamped_4d2ed0(void* self, int value) {
    Clamp(self, 0x64, value, 0x1);
}

// 0x004D2EF0  +0x68, at most 0x7fff
void NFS_THISCALL SetClamped_4d2ef0(void* self, int value) {
    Clamp(self, 0x68, value, 0x7fff);
}

// 0x004D32A0  +0x04, at most 0xa
void NFS_THISCALL SetClamped_4d32a0(void* self, int value) {
    Clamp(self, 0x04, value, 0xa);
}

// 0x004D32C0  +0x08, at most 0x64
void NFS_THISCALL SetClamped_4d32c0(void* self, int value) {
    Clamp(self, 0x08, value, 0x64);
}

// 0x004D32E0  +0x0c, at most 0x2710
void NFS_THISCALL SetClamped_4d32e0(void* self, int value) {
    Clamp(self, 0x0c, value, 0x2710);
}

// 0x004D3310  +0x10, at most 0x8013
void NFS_THISCALL SetClamped_4d3310(void* self, int value) {
    Clamp(self, 0x10, value, 0x8013);
}

// 0x004D3340  +0x14, at most 0x10000
void NFS_THISCALL SetClamped_4d3340(void* self, int value) {
    Clamp(self, 0x14, value, 0x10000);
}

// 0x004D33A0  +0x1c, at most 0x400
void NFS_THISCALL SetClamped_4d33a0(void* self, int value) {
    Clamp(self, 0x1c, value, 0x400);
}

// 0x004D3540  +0x04, at most 0x3c
void NFS_THISCALL SetClamped_4d3540(void* self, int value) {
    Clamp(self, 0x04, value, 0x3c);
}

// 0x004D3560  +0x08, at most 0x2710
void NFS_THISCALL SetClamped_4d3560(void* self, int value) {
    Clamp(self, 0x08, value, 0x2710);
}

// 0x004D3590  +0x0c, at most 0x8013
void NFS_THISCALL SetClamped_4d3590(void* self, int value) {
    Clamp(self, 0x0c, value, 0x8013);
}

// 0x004D35C0  +0x10, at most 0x10000
void NFS_THISCALL SetClamped_4d35c0(void* self, int value) {
    Clamp(self, 0x10, value, 0x10000);
}

// 0x004D3620  +0x18, at most 0x400
void NFS_THISCALL SetClamped_4d3620(void* self, int value) {
    Clamp(self, 0x18, value, 0x400);
}

// 0x004D3650  +0x1c, at most 0x61a8
void NFS_THISCALL SetClamped_4d3650(void* self, int value) {
    Clamp(self, 0x1c, value, 0x61a8);
}

// 0x004D3680  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4d3680(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004D36B0  +0x24, at most 0x7fff
void NFS_THISCALL SetClamped_4d36b0(void* self, int value) {
    Clamp(self, 0x24, value, 0x7fff);
}

// 0x004D3890  +0x04, at most 0x3c
void NFS_THISCALL SetClamped_4d3890(void* self, int value) {
    Clamp(self, 0x04, value, 0x3c);
}

// 0x004D38B0  +0x08, at most 0x2710
void NFS_THISCALL SetClamped_4d38b0(void* self, int value) {
    Clamp(self, 0x08, value, 0x2710);
}

// 0x004D38E0  +0x0c, at most 0x8013
void NFS_THISCALL SetClamped_4d38e0(void* self, int value) {
    Clamp(self, 0x0c, value, 0x8013);
}

// 0x004D3910  +0x10, at most 0x10000
void NFS_THISCALL SetClamped_4d3910(void* self, int value) {
    Clamp(self, 0x10, value, 0x10000);
}

// 0x004D3970  +0x18, at most 0x61a8
void NFS_THISCALL SetClamped_4d3970(void* self, int value) {
    Clamp(self, 0x18, value, 0x61a8);
}

// 0x004D39A0  +0x1c, at most 0x7fff
void NFS_THISCALL SetClamped_4d39a0(void* self, int value) {
    Clamp(self, 0x1c, value, 0x7fff);
}

// 0x004D39D0  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4d39d0(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004D3A00  +0x24, at most 0x1
void NFS_THISCALL SetClamped_4d3a00(void* self, int value) {
    Clamp(self, 0x24, value, 0x1);
}

// 0x004D3BD0  +0x04, at most 0x64
void NFS_THISCALL SetClamped_4d3bd0(void* self, int value) {
    Clamp(self, 0x04, value, 0x64);
}

// 0x004D3C00  +0x0c, at most 0x2710
void NFS_THISCALL SetClamped_4d3c00(void* self, int value) {
    Clamp(self, 0x0c, value, 0x2710);
}

// 0x004D3C30  +0x10, at most 0x8013
void NFS_THISCALL SetClamped_4d3c30(void* self, int value) {
    Clamp(self, 0x10, value, 0x8013);
}

// 0x004D3C60  +0x14, at most 0x10000
void NFS_THISCALL SetClamped_4d3c60(void* self, int value) {
    Clamp(self, 0x14, value, 0x10000);
}

// 0x004D3CC0  +0x1c, at most 0x400
void NFS_THISCALL SetClamped_4d3cc0(void* self, int value) {
    Clamp(self, 0x1c, value, 0x400);
}

// 0x004D3CF0  +0x20, at most 0x400
void NFS_THISCALL SetClamped_4d3cf0(void* self, int value) {
    Clamp(self, 0x20, value, 0x400);
}

// 0x004D3D20  +0x24, at most 0x1
void NFS_THISCALL SetClamped_4d3d20(void* self, int value) {
    Clamp(self, 0x24, value, 0x1);
}

// 0x004D3D50  +0x28, at most 0x1
void NFS_THISCALL SetClamped_4d3d50(void* self, int value) {
    Clamp(self, 0x28, value, 0x1);
}

// 0x004D3D70  +0x2c, at most 0x1
void NFS_THISCALL SetClamped_4d3d70(void* self, int value) {
    Clamp(self, 0x2c, value, 0x1);
}

// 0x004D3F60  +0x04, at most 0xf
void NFS_THISCALL SetClamped_4d3f60(void* self, int value) {
    Clamp(self, 0x04, value, 0xf);
}

// 0x004D3F80  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4d3f80(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004D3FB0  +0x0c, at most 0x1fff
void NFS_THISCALL SetClamped_4d3fb0(void* self, int value) {
    Clamp(self, 0x0c, value, 0x1fff);
}

// 0x004D3FE0  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4d3fe0(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004D4010  +0x14, at most 0x2
void NFS_THISCALL SetClamped_4d4010(void* self, int value) {
    Clamp(self, 0x14, value, 0x2);
}

// 0x004D4030  +0x18, at most 0x7f
void NFS_THISCALL SetClamped_4d4030(void* self, int value) {
    Clamp(self, 0x18, value, 0x7f);
}

// 0x004D4050  +0x1c, at most 0x400
void NFS_THISCALL SetClamped_4d4050(void* self, int value) {
    Clamp(self, 0x1c, value, 0x400);
}

// 0x004D4080  +0x20, at most 0x61a8
void NFS_THISCALL SetClamped_4d4080(void* self, int value) {
    Clamp(self, 0x20, value, 0x61a8);
}

// 0x004D40B0  +0x24, at most 0x61a8
void NFS_THISCALL SetClamped_4d40b0(void* self, int value) {
    Clamp(self, 0x24, value, 0x61a8);
}

// 0x004D40E0  +0x28, at most 0x7fff
void NFS_THISCALL SetClamped_4d40e0(void* self, int value) {
    Clamp(self, 0x28, value, 0x7fff);
}

// 0x004D4110  +0x2c, at most 0x7fff
void NFS_THISCALL SetClamped_4d4110(void* self, int value) {
    Clamp(self, 0x2c, value, 0x7fff);
}

// 0x004D4320  +0x04, at most 0xf
void NFS_THISCALL SetClamped_4d4320(void* self, int value) {
    Clamp(self, 0x04, value, 0xf);
}

// 0x004D4340  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4d4340(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004D4370  +0x0c, at most 0x1fff
void NFS_THISCALL SetClamped_4d4370(void* self, int value) {
    Clamp(self, 0x0c, value, 0x1fff);
}

// 0x004D43A0  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4d43a0(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004D43D0  +0x14, at most 0x2
void NFS_THISCALL SetClamped_4d43d0(void* self, int value) {
    Clamp(self, 0x14, value, 0x2);
}

// 0x004D43F0  +0x18, at most 0x7f
void NFS_THISCALL SetClamped_4d43f0(void* self, int value) {
    Clamp(self, 0x18, value, 0x7f);
}

// 0x004D4410  +0x1c, at most 0x400
void NFS_THISCALL SetClamped_4d4410(void* self, int value) {
    Clamp(self, 0x1c, value, 0x400);
}

// 0x004D4440  +0x20, at most 0x61a8
void NFS_THISCALL SetClamped_4d4440(void* self, int value) {
    Clamp(self, 0x20, value, 0x61a8);
}

// 0x004D4470  +0x24, at most 0x61a8
void NFS_THISCALL SetClamped_4d4470(void* self, int value) {
    Clamp(self, 0x24, value, 0x61a8);
}

// 0x004D44A0  +0x28, at most 0x7fff
void NFS_THISCALL SetClamped_4d44a0(void* self, int value) {
    Clamp(self, 0x28, value, 0x7fff);
}

// 0x004D44D0  +0x2c, at most 0x7fff
void NFS_THISCALL SetClamped_4d44d0(void* self, int value) {
    Clamp(self, 0x2c, value, 0x7fff);
}

// 0x004D46E0  +0x04, at most 0x32
void NFS_THISCALL SetClamped_4d46e0(void* self, int value) {
    Clamp(self, 0x04, value, 0x32);
}

// 0x004D4700  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4d4700(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004D4730  +0x0c, at most 0x4000
void NFS_THISCALL SetClamped_4d4730(void* self, int value) {
    Clamp(self, 0x0c, value, 0x4000);
}

// 0x004D4760  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4d4760(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004D4790  +0x14, at most 0x2
void NFS_THISCALL SetClamped_4d4790(void* self, int value) {
    Clamp(self, 0x14, value, 0x2);
}

// 0x004D47B0  +0x18, at most 0x61a8
void NFS_THISCALL SetClamped_4d47b0(void* self, int value) {
    Clamp(self, 0x18, value, 0x61a8);
}

// 0x004D47E0  +0x1c, at most 0x61a8
void NFS_THISCALL SetClamped_4d47e0(void* self, int value) {
    Clamp(self, 0x1c, value, 0x61a8);
}

// 0x004D4810  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4d4810(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004D4840  +0x24, at most 0x7fff
void NFS_THISCALL SetClamped_4d4840(void* self, int value) {
    Clamp(self, 0x24, value, 0x7fff);
}

// 0x004D49F0  +0x04, at most 0x4000
void NFS_THISCALL SetClamped_4d49f0(void* self, int value) {
    Clamp(self, 0x04, value, 0x4000);
}

// 0x004D4A20  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4d4a20(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004D4A50  +0x0c, at most 0x7fff
void NFS_THISCALL SetClamped_4d4a50(void* self, int value) {
    Clamp(self, 0x0c, value, 0x7fff);
}

// 0x004D4A80  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4d4a80(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004D4AB0  +0x14, at most 0xffff
void NFS_THISCALL SetClamped_4d4ab0(void* self, int value) {
    Clamp(self, 0x14, value, 0xffff);
}

// 0x004D4AE0  +0x18, at most 0x410
void NFS_THISCALL SetClamped_4d4ae0(void* self, int value) {
    Clamp(self, 0x18, value, 0x410);
}

// 0x004D4B10  +0x1c, at most 0x3ff
void NFS_THISCALL SetClamped_4d4b10(void* self, int value) {
    Clamp(self, 0x1c, value, 0x3ff);
}

// 0x004D4B40  +0x20, at most 0x1
void NFS_THISCALL SetClamped_4d4b40(void* self, int value) {
    Clamp(self, 0x20, value, 0x1);
}

// 0x004D4B60  +0x24, at most 0x7fff
void NFS_THISCALL SetClamped_4d4b60(void* self, int value) {
    Clamp(self, 0x24, value, 0x7fff);
}

// 0x004D4B90  +0x28, at most 0x61a8
void NFS_THISCALL SetClamped_4d4b90(void* self, int value) {
    Clamp(self, 0x28, value, 0x61a8);
}

// 0x004D4BC0  +0x2c, at most 0x61a8
void NFS_THISCALL SetClamped_4d4bc0(void* self, int value) {
    Clamp(self, 0x2c, value, 0x61a8);
}

// 0x004D4BF0  +0x30, at most 0x7fff
void NFS_THISCALL SetClamped_4d4bf0(void* self, int value) {
    Clamp(self, 0x30, value, 0x7fff);
}

// 0x004D4C20  +0x34, at most 0x7fff
void NFS_THISCALL SetClamped_4d4c20(void* self, int value) {
    Clamp(self, 0x34, value, 0x7fff);
}

// 0x004D4C50  +0x38, at most 0x3c
void NFS_THISCALL SetClamped_4d4c50(void* self, int value) {
    Clamp(self, 0x38, value, 0x3c);
}

// 0x004D4EA0  +0x04, at most 0x7fff
void NFS_THISCALL SetClamped_4d4ea0(void* self, int value) {
    Clamp(self, 0x04, value, 0x7fff);
}

// 0x004D4F30  +0x10, at most 0x410
void NFS_THISCALL SetClamped_4d4f30(void* self, int value) {
    Clamp(self, 0x10, value, 0x410);
}

// 0x004D5090  +0x04, at most 0xf
void NFS_THISCALL SetClamped_4d5090(void* self, int value) {
    Clamp(self, 0x04, value, 0xf);
}

// 0x004D50B0  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4d50b0(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004D5110  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4d5110(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004D5140  +0x14, at most 0x3ff
void NFS_THISCALL SetClamped_4d5140(void* self, int value) {
    Clamp(self, 0x14, value, 0x3ff);
}

// 0x004D5170  +0x18, at most 0x61a8
void NFS_THISCALL SetClamped_4d5170(void* self, int value) {
    Clamp(self, 0x18, value, 0x61a8);
}

// 0x004D51A0  +0x1c, at most 0x61a8
void NFS_THISCALL SetClamped_4d51a0(void* self, int value) {
    Clamp(self, 0x1c, value, 0x61a8);
}

// 0x004D51D0  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4d51d0(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004D5200  +0x24, at most 0x7fff
void NFS_THISCALL SetClamped_4d5200(void* self, int value) {
    Clamp(self, 0x24, value, 0x7fff);
}

// 0x004D53E0  +0x04, at most 0xf
void NFS_THISCALL SetClamped_4d53e0(void* self, int value) {
    Clamp(self, 0x04, value, 0xf);
}

// 0x004D5400  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4d5400(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004D5460  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4d5460(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004D5490  +0x14, at most 0x61a8
void NFS_THISCALL SetClamped_4d5490(void* self, int value) {
    Clamp(self, 0x14, value, 0x61a8);
}

// 0x004D54C0  +0x18, at most 0x61a8
void NFS_THISCALL SetClamped_4d54c0(void* self, int value) {
    Clamp(self, 0x18, value, 0x61a8);
}

// 0x004D54F0  +0x1c, at most 0x7fff
void NFS_THISCALL SetClamped_4d54f0(void* self, int value) {
    Clamp(self, 0x1c, value, 0x7fff);
}

// 0x004D5520  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4d5520(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004D62C0  +0x04, at most 0x7fff
void NFS_THISCALL SetClamped_4d62c0(void* self, int value) {
    Clamp(self, 0x04, value, 0x7fff);
}

// 0x004D6320  +0x0c, at most 0xffff
void NFS_THISCALL SetClamped_4d6320(void* self, int value) {
    Clamp(self, 0x0c, value, 0xffff);
}

// 0x004D6350  +0x10, at most 0x400
void NFS_THISCALL SetClamped_4d6350(void* self, int value) {
    Clamp(self, 0x10, value, 0x400);
}

// 0x004D6380  +0x14, at most 0x7
void NFS_THISCALL SetClamped_4d6380(void* self, int value) {
    Clamp(self, 0x14, value, 0x7);
}

// 0x004D63A0  +0x18, at most 0x61a8
void NFS_THISCALL SetClamped_4d63a0(void* self, int value) {
    Clamp(self, 0x18, value, 0x61a8);
}

// 0x004D63D0  +0x1c, at most 0x61a8
void NFS_THISCALL SetClamped_4d63d0(void* self, int value) {
    Clamp(self, 0x1c, value, 0x61a8);
}

// 0x004D6400  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4d6400(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004D6430  +0x24, at most 0x7fff
void NFS_THISCALL SetClamped_4d6430(void* self, int value) {
    Clamp(self, 0x24, value, 0x7fff);
}

// 0x004D65F0  +0x04, at most 0x2
void NFS_THISCALL SetClamped_4d65f0(void* self, int value) {
    Clamp(self, 0x04, value, 0x2);
}

// 0x004D6610  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4d6610(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004D6640  +0x0c, at most 0xffff
void NFS_THISCALL SetClamped_4d6640(void* self, int value) {
    Clamp(self, 0x0c, value, 0xffff);
}

// 0x004D6670  +0x10, at most 0x1
void NFS_THISCALL SetClamped_4d6670(void* self, int value) {
    Clamp(self, 0x10, value, 0x1);
}

// 0x004D6690  +0x14, at most 0x4000
void NFS_THISCALL SetClamped_4d6690(void* self, int value) {
    Clamp(self, 0x14, value, 0x4000);
}

// 0x004D66C0  +0x18, at most 0x61a8
void NFS_THISCALL SetClamped_4d66c0(void* self, int value) {
    Clamp(self, 0x18, value, 0x61a8);
}

// 0x004D66F0  +0x1c, at most 0x61a8
void NFS_THISCALL SetClamped_4d66f0(void* self, int value) {
    Clamp(self, 0x1c, value, 0x61a8);
}

// 0x004D6720  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4d6720(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004D6750  +0x24, at most 0x7fff
void NFS_THISCALL SetClamped_4d6750(void* self, int value) {
    Clamp(self, 0x24, value, 0x7fff);
}

// 0x004D6920  +0x04, at most 0x7fff
void NFS_THISCALL SetClamped_4d6920(void* self, int value) {
    Clamp(self, 0x04, value, 0x7fff);
}

// 0x004D6950  +0x08, at most 0xffff
void NFS_THISCALL SetClamped_4d6950(void* self, int value) {
    Clamp(self, 0x08, value, 0xffff);
}

// 0x004D6980  +0x0c, at most 0x1
void NFS_THISCALL SetClamped_4d6980(void* self, int value) {
    Clamp(self, 0x0c, value, 0x1);
}

// 0x004D69A0  +0x10, at most 0x3fff
void NFS_THISCALL SetClamped_4d69a0(void* self, int value) {
    Clamp(self, 0x10, value, 0x3fff);
}

// 0x004D69D0  +0x14, at most 0x61a8
void NFS_THISCALL SetClamped_4d69d0(void* self, int value) {
    Clamp(self, 0x14, value, 0x61a8);
}

// 0x004D6A00  +0x18, at most 0x61a8
void NFS_THISCALL SetClamped_4d6a00(void* self, int value) {
    Clamp(self, 0x18, value, 0x61a8);
}

// 0x004D6A30  +0x1c, at most 0x7fff
void NFS_THISCALL SetClamped_4d6a30(void* self, int value) {
    Clamp(self, 0x1c, value, 0x7fff);
}

// 0x004D6A60  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4d6a60(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004D6C20  +0x04, at most 0x2
void NFS_THISCALL SetClamped_4d6c20(void* self, int value) {
    Clamp(self, 0x04, value, 0x2);
}

// 0x004D6C40  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4d6c40(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004D6C70  +0x0c, at most 0x1fff
void NFS_THISCALL SetClamped_4d6c70(void* self, int value) {
    Clamp(self, 0x0c, value, 0x1fff);
}

// 0x004D6CA0  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4d6ca0(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004D6CD0  +0x14, at most 0x2
void NFS_THISCALL SetClamped_4d6cd0(void* self, int value) {
    Clamp(self, 0x14, value, 0x2);
}

// 0x004D6CF0  +0x18, at most 0x1
void NFS_THISCALL SetClamped_4d6cf0(void* self, int value) {
    Clamp(self, 0x18, value, 0x1);
}

// 0x004D6E60  +0x04, at most 0x7fff
void NFS_THISCALL SetClamped_4d6e60(void* self, int value) {
    Clamp(self, 0x04, value, 0x7fff);
}

// 0x004D6E90  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4d6e90(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004D6EC0  +0x0c, at most 0x7fff
void NFS_THISCALL SetClamped_4d6ec0(void* self, int value) {
    Clamp(self, 0x0c, value, 0x7fff);
}

// 0x004D6EF0  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4d6ef0(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004D6F20  +0x14, at most 0x3
void NFS_THISCALL SetClamped_4d6f20(void* self, int value) {
    Clamp(self, 0x14, value, 0x3);
}

// 0x004D6F70  +0x1c, at most 0x3ff
void NFS_THISCALL SetClamped_4d6f70(void* self, int value) {
    Clamp(self, 0x1c, value, 0x3ff);
}

// 0x004D6FA0  +0x20, at most 0x3e8
void NFS_THISCALL SetClamped_4d6fa0(void* self, int value) {
    Clamp(self, 0x20, value, 0x3e8);
}

// 0x004D6FD0  +0x24, at most 0x400
void NFS_THISCALL SetClamped_4d6fd0(void* self, int value) {
    Clamp(self, 0x24, value, 0x400);
}

// 0x004D7000  +0x28, at most 0x3ff
void NFS_THISCALL SetClamped_4d7000(void* self, int value) {
    Clamp(self, 0x28, value, 0x3ff);
}

// 0x004D7030  +0x2c, at most 0x3ff
void NFS_THISCALL SetClamped_4d7030(void* self, int value) {
    Clamp(self, 0x2c, value, 0x3ff);
}

// 0x004D7060  +0x30, at most 0x5
void NFS_THISCALL SetClamped_4d7060(void* self, int value) {
    Clamp(self, 0x30, value, 0x5);
}

// 0x004D7100  +0x3c, at most 0x3ff
void NFS_THISCALL SetClamped_4d7100(void* self, int value) {
    Clamp(self, 0x3c, value, 0x3ff);
}

// 0x004D71B0  +0x48, at most 0x3ff
void NFS_THISCALL SetClamped_4d71b0(void* self, int value) {
    Clamp(self, 0x48, value, 0x3ff);
}

// 0x004D71E0  +0x4c, at most 0x61a8
void NFS_THISCALL SetClamped_4d71e0(void* self, int value) {
    Clamp(self, 0x4c, value, 0x61a8);
}

// 0x004D7210  +0x50, at most 0x61a8
void NFS_THISCALL SetClamped_4d7210(void* self, int value) {
    Clamp(self, 0x50, value, 0x61a8);
}

// 0x004D7240  +0x54, at most 0x7fff
void NFS_THISCALL SetClamped_4d7240(void* self, int value) {
    Clamp(self, 0x54, value, 0x7fff);
}

// 0x004D7270  +0x58, at most 0x7fff
void NFS_THISCALL SetClamped_4d7270(void* self, int value) {
    Clamp(self, 0x58, value, 0x7fff);
}

// 0x004D75C0  +0x04, at most 0x7fff
void NFS_THISCALL SetClamped_4d75c0(void* self, int value) {
    Clamp(self, 0x04, value, 0x7fff);
}

// 0x004D7620  +0x0c, at most 0x1
void NFS_THISCALL SetClamped_4d7620(void* self, int value) {
    Clamp(self, 0x0c, value, 0x1);
}

// 0x004D7640  +0x10, at most 0x7fff
void NFS_THISCALL Csis_FX_Helicopter_SetHELI_Volume(void* self, int value) {
    Clamp(self, 0x10, value, 0x7fff);
}

// 0x004D7670  +0x14, at most 0xffff
void NFS_THISCALL Csis_FX_Helicopter_SetHELI_Azmuth(void* self, int value) {
    Clamp(self, 0x14, value, 0xffff);
}

// 0x004D76A0  +0x18, at most 0x400
void NFS_THISCALL Csis_FX_Helicopter_SetHELI_Speed(void* self, int value) {
    Clamp(self, 0x18, value, 0x400);
}

// 0x004D7700  +0x20, at most 0x61a8
void NFS_THISCALL SetClamped_4d7700(void* self, int value) {
    Clamp(self, 0x20, value, 0x61a8);
}

// 0x004D7730  +0x24, at most 0x61a8
void NFS_THISCALL SetClamped_4d7730(void* self, int value) {
    Clamp(self, 0x24, value, 0x61a8);
}

// 0x004D7760  +0x28, at most 0x7fff
void NFS_THISCALL Csis_FX_Helicopter_SetHELI_FX_Dry(void* self, int value) {
    Clamp(self, 0x28, value, 0x7fff);
}

// 0x004D7790  +0x2c, at most 0x7fff
void NFS_THISCALL SetClamped_4d7790(void* self, int value) {
    Clamp(self, 0x2c, value, 0x7fff);
}

// 0x004D77C0  +0x30, at most 0x3ff
void NFS_THISCALL Csis_FX_Helicopter_SetHELI_Rotation(void* self, int value) {
    Clamp(self, 0x30, value, 0x3ff);
}

// 0x004D79D0  +0x04, at most 0x3
void NFS_THISCALL SetClamped_4d79d0(void* self, int value) {
    Clamp(self, 0x04, value, 0x3);
}

// 0x004D7A20  +0x0c, at most 0x7fff
void NFS_THISCALL SetClamped_4d7a20(void* self, int value) {
    Clamp(self, 0x0c, value, 0x7fff);
}

// 0x004D7AB0  +0x18, at most 0x1
void NFS_THISCALL SetClamped_4d7ab0(void* self, int value) {
    Clamp(self, 0x18, value, 0x1);
}

// 0x004D7AD0  +0x1c, at most 0x61a8
void NFS_THISCALL SetClamped_4d7ad0(void* self, int value) {
    Clamp(self, 0x1c, value, 0x61a8);
}

// 0x004D7B00  +0x20, at most 0x61a8
void NFS_THISCALL SetClamped_4d7b00(void* self, int value) {
    Clamp(self, 0x20, value, 0x61a8);
}

// 0x004D7B30  +0x24, at most 0x7fff
void NFS_THISCALL SetClamped_4d7b30(void* self, int value) {
    Clamp(self, 0x24, value, 0x7fff);
}

// 0x004D7B60  +0x28, at most 0x7fff
void NFS_THISCALL SetClamped_4d7b60(void* self, int value) {
    Clamp(self, 0x28, value, 0x7fff);
}

// 0x004D7D60  +0x04, at most 0x7fff
void NFS_THISCALL SetClamped_4d7d60(void* self, int value) {
    Clamp(self, 0x04, value, 0x7fff);
}

// 0x004D7D90  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4d7d90(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004D7E20  +0x14, at most 0x1
void NFS_THISCALL SetClamped_4d7e20(void* self, int value) {
    Clamp(self, 0x14, value, 0x1);
}

// 0x004D7E40  +0x18, at most 0x7fff
void NFS_THISCALL SetClamped_4d7e40(void* self, int value) {
    Clamp(self, 0x18, value, 0x7fff);
}

// 0x004D7E70  +0x1c, at most 0x1
void NFS_THISCALL SetClamped_4d7e70(void* self, int value) {
    Clamp(self, 0x1c, value, 0x1);
}

// 0x004D7E90  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4d7e90(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004D8050  +0x04, at most 0x7fff
void NFS_THISCALL SetClamped_4d8050(void* self, int value) {
    Clamp(self, 0x04, value, 0x7fff);
}

// 0x004D8080  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4d8080(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004D8110  +0x14, at most 0x7fff
void NFS_THISCALL SetClamped_4d8110(void* self, int value) {
    Clamp(self, 0x14, value, 0x7fff);
}

// 0x004D8140  +0x18, at most 0x1
void NFS_THISCALL SetClamped_4d8140(void* self, int value) {
    Clamp(self, 0x18, value, 0x1);
}

// 0x004D82C0  +0x04, at most 0x7fff
void NFS_THISCALL SetClamped_4d82c0(void* self, int value) {
    Clamp(self, 0x04, value, 0x7fff);
}

// 0x004D82F0  +0x08, at most 0x2328
void NFS_THISCALL SetClamped_4d82f0(void* self, int value) {
    Clamp(self, 0x08, value, 0x2328);
}

// 0x004D8320  +0x0c, at most 0xffff
void NFS_THISCALL SetClamped_4d8320(void* self, int value) {
    Clamp(self, 0x0c, value, 0xffff);
}

// 0x004D8350  +0x10, at most 0x10
void NFS_THISCALL SetClamped_4d8350(void* self, int value) {
    Clamp(self, 0x10, value, 0x10);
}

// 0x004D8370  +0x14, at most 0x7f
void NFS_THISCALL SetClamped_4d8370(void* self, int value) {
    Clamp(self, 0x14, value, 0x7f);
}

// 0x004D8390  +0x18, at most 0x61a8
void NFS_THISCALL SetClamped_4d8390(void* self, int value) {
    Clamp(self, 0x18, value, 0x61a8);
}

// 0x004D83C0  +0x1c, at most 0x61a8
void NFS_THISCALL SetClamped_4d83c0(void* self, int value) {
    Clamp(self, 0x1c, value, 0x61a8);
}

// 0x004D83F0  +0x20, at most 0x7fff
void NFS_THISCALL SetClamped_4d83f0(void* self, int value) {
    Clamp(self, 0x20, value, 0x7fff);
}

// 0x004D8420  +0x24, at most 0x7fff
void NFS_THISCALL SetClamped_4d8420(void* self, int value) {
    Clamp(self, 0x24, value, 0x7fff);
}

// 0x004D85D0  +0x04, at most 0x5
void NFS_THISCALL SetClamped_4d85d0(void* self, int value) {
    Clamp(self, 0x04, value, 0x5);
}

// 0x004D85F0  +0x08, at most 0x7fff
void NFS_THISCALL SetClamped_4d85f0(void* self, int value) {
    Clamp(self, 0x08, value, 0x7fff);
}

// 0x004D8620  +0x0c, at most 0x400
void NFS_THISCALL SetClamped_4d8620(void* self, int value) {
    Clamp(self, 0x0c, value, 0x400);
}

// 0x004D8650  +0x10, at most 0xffff
void NFS_THISCALL SetClamped_4d8650(void* self, int value) {
    Clamp(self, 0x10, value, 0xffff);
}

// 0x004D8680  +0x14, at most 0x400
void NFS_THISCALL SetClamped_4d8680(void* self, int value) {
    Clamp(self, 0x14, value, 0x400);
}

// 0x004D86B0  +0x18, at most 0x2710
void NFS_THISCALL SetClamped_4d86b0(void* self, int value) {
    Clamp(self, 0x18, value, 0x2710);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ac440, nfs::audio::SetClamped_4ac440);
NFS_DIAGNOSTIC_CODE(0x004ac440, nfs::audio::SetClamped_4ac440);
NFS_BIND_CODE(0x004ac470, nfs::audio::SetClamped_4ac470);
NFS_DIAGNOSTIC_CODE(0x004ac470, nfs::audio::SetClamped_4ac470);
NFS_BIND_CODE(0x004ac4a0, nfs::audio::SetClamped_4ac4a0);
NFS_DIAGNOSTIC_CODE(0x004ac4a0, nfs::audio::SetClamped_4ac4a0);
NFS_BIND_CODE(0x004ac4d0, nfs::audio::SetClamped_4ac4d0);
NFS_DIAGNOSTIC_CODE(0x004ac4d0, nfs::audio::SetClamped_4ac4d0);
NFS_BIND_CODE(0x004ac5e0, nfs::audio::SetClamped_4ac5e0);
NFS_DIAGNOSTIC_CODE(0x004ac5e0, nfs::audio::SetClamped_4ac5e0);
NFS_BIND_CODE(0x004ac610, nfs::audio::SetClamped_4ac610);
NFS_DIAGNOSTIC_CODE(0x004ac610, nfs::audio::SetClamped_4ac610);
NFS_BIND_CODE(0x004ac640, nfs::audio::SetClamped_4ac640);
NFS_DIAGNOSTIC_CODE(0x004ac640, nfs::audio::SetClamped_4ac640);
NFS_BIND_CODE(0x004ac670, nfs::audio::SetClamped_4ac670);
NFS_DIAGNOSTIC_CODE(0x004ac670, nfs::audio::SetClamped_4ac670);
NFS_BIND_CODE(0x004ac7a0, nfs::audio::SetClamped_4ac7a0);
NFS_DIAGNOSTIC_CODE(0x004ac7a0, nfs::audio::SetClamped_4ac7a0);
NFS_BIND_CODE(0x004ac7e0, nfs::audio::SetClamped_4ac7e0);
NFS_DIAGNOSTIC_CODE(0x004ac7e0, nfs::audio::SetClamped_4ac7e0);
NFS_BIND_CODE(0x004ac810, nfs::audio::SetClamped_4ac810);
NFS_DIAGNOSTIC_CODE(0x004ac810, nfs::audio::SetClamped_4ac810);
NFS_BIND_CODE(0x004ac840, nfs::audio::SetClamped_4ac840);
NFS_DIAGNOSTIC_CODE(0x004ac840, nfs::audio::SetClamped_4ac840);
NFS_BIND_CODE(0x004aca30, nfs::audio::SetClamped_4aca30);
NFS_DIAGNOSTIC_CODE(0x004aca30, nfs::audio::SetClamped_4aca30);
NFS_BIND_CODE(0x004aca90, nfs::audio::SetClamped_4aca90);
NFS_DIAGNOSTIC_CODE(0x004aca90, nfs::audio::SetClamped_4aca90);
NFS_BIND_CODE(0x004acae0, nfs::audio::SetClamped_4acae0);
NFS_DIAGNOSTIC_CODE(0x004acae0, nfs::audio::SetClamped_4acae0);
NFS_BIND_CODE(0x004acb10, nfs::audio::SetClamped_4acb10);
NFS_DIAGNOSTIC_CODE(0x004acb10, nfs::audio::SetClamped_4acb10);
NFS_BIND_CODE(0x004acc60, nfs::audio::SetClamped_4acc60);
NFS_DIAGNOSTIC_CODE(0x004acc60, nfs::audio::SetClamped_4acc60);
NFS_BIND_CODE(0x004accc0, nfs::audio::SetClamped_4accc0);
NFS_DIAGNOSTIC_CODE(0x004accc0, nfs::audio::SetClamped_4accc0);
NFS_BIND_CODE(0x004accf0, nfs::audio::SetClamped_4accf0);
NFS_DIAGNOSTIC_CODE(0x004accf0, nfs::audio::SetClamped_4accf0);
NFS_BIND_CODE(0x004acdf0, nfs::audio::SetClamped_4acdf0);
NFS_DIAGNOSTIC_CODE(0x004acdf0, nfs::audio::SetClamped_4acdf0);
NFS_BIND_CODE(0x004ace20, nfs::audio::SetClamped_4ace20);
NFS_DIAGNOSTIC_CODE(0x004ace20, nfs::audio::SetClamped_4ace20);
NFS_BIND_CODE(0x004ace80, nfs::audio::SetClamped_4ace80);
NFS_DIAGNOSTIC_CODE(0x004ace80, nfs::audio::SetClamped_4ace80);
NFS_BIND_CODE(0x004aceb0, nfs::audio::SetClamped_4aceb0);
NFS_DIAGNOSTIC_CODE(0x004aceb0, nfs::audio::SetClamped_4aceb0);
NFS_BIND_CODE(0x004ad690, nfs::audio::SetClamped_4ad690);
NFS_DIAGNOSTIC_CODE(0x004ad690, nfs::audio::SetClamped_4ad690);
NFS_BIND_CODE(0x004ad6b0, nfs::audio::SetClamped_4ad6b0);
NFS_DIAGNOSTIC_CODE(0x004ad6b0, nfs::audio::SetClamped_4ad6b0);
NFS_BIND_CODE(0x004ad6e0, nfs::audio::SetClamped_4ad6e0);
NFS_DIAGNOSTIC_CODE(0x004ad6e0, nfs::audio::SetClamped_4ad6e0);
NFS_BIND_CODE(0x004ad710, nfs::audio::SetClamped_4ad710);
NFS_DIAGNOSTIC_CODE(0x004ad710, nfs::audio::SetClamped_4ad710);
NFS_BIND_CODE(0x004ad740, nfs::audio::SetClamped_4ad740);
NFS_DIAGNOSTIC_CODE(0x004ad740, nfs::audio::SetClamped_4ad740);
NFS_BIND_CODE(0x004ad770, nfs::audio::SetClamped_4ad770);
NFS_DIAGNOSTIC_CODE(0x004ad770, nfs::audio::SetClamped_4ad770);
NFS_BIND_CODE(0x004ad7a0, nfs::audio::SetClamped_4ad7a0);
NFS_DIAGNOSTIC_CODE(0x004ad7a0, nfs::audio::SetClamped_4ad7a0);
NFS_BIND_CODE(0x004ad7d0, nfs::audio::SetClamped_4ad7d0);
NFS_DIAGNOSTIC_CODE(0x004ad7d0, nfs::audio::SetClamped_4ad7d0);
NFS_BIND_CODE(0x004ad800, nfs::audio::SetClamped_4ad800);
NFS_DIAGNOSTIC_CODE(0x004ad800, nfs::audio::SetClamped_4ad800);
NFS_BIND_CODE(0x004ad830, nfs::audio::SetClamped_4ad830);
NFS_DIAGNOSTIC_CODE(0x004ad830, nfs::audio::SetClamped_4ad830);
NFS_BIND_CODE(0x004ada20, nfs::audio::SetClamped_4ada20);
NFS_DIAGNOSTIC_CODE(0x004ada20, nfs::audio::SetClamped_4ada20);
NFS_BIND_CODE(0x004ada40, nfs::audio::SetClamped_4ada40);
NFS_DIAGNOSTIC_CODE(0x004ada40, nfs::audio::SetClamped_4ada40);
NFS_BIND_CODE(0x004ada70, nfs::audio::SetClamped_4ada70);
NFS_DIAGNOSTIC_CODE(0x004ada70, nfs::audio::SetClamped_4ada70);
NFS_BIND_CODE(0x004adaa0, nfs::audio::SetClamped_4adaa0);
NFS_DIAGNOSTIC_CODE(0x004adaa0, nfs::audio::SetClamped_4adaa0);
NFS_BIND_CODE(0x004adad0, nfs::audio::SetClamped_4adad0);
NFS_DIAGNOSTIC_CODE(0x004adad0, nfs::audio::SetClamped_4adad0);
NFS_BIND_CODE(0x004adb00, nfs::audio::SetClamped_4adb00);
NFS_DIAGNOSTIC_CODE(0x004adb00, nfs::audio::SetClamped_4adb00);
NFS_BIND_CODE(0x004adb30, nfs::audio::SetClamped_4adb30);
NFS_DIAGNOSTIC_CODE(0x004adb30, nfs::audio::SetClamped_4adb30);
NFS_BIND_CODE(0x004adb60, nfs::audio::SetClamped_4adb60);
NFS_DIAGNOSTIC_CODE(0x004adb60, nfs::audio::SetClamped_4adb60);
NFS_BIND_CODE(0x004adb90, nfs::audio::SetClamped_4adb90);
NFS_DIAGNOSTIC_CODE(0x004adb90, nfs::audio::SetClamped_4adb90);
NFS_BIND_CODE(0x004adbc0, nfs::audio::SetClamped_4adbc0);
NFS_DIAGNOSTIC_CODE(0x004adbc0, nfs::audio::SetClamped_4adbc0);
NFS_BIND_CODE(0x004addb0, nfs::audio::SetClamped_4addb0);
NFS_DIAGNOSTIC_CODE(0x004addb0, nfs::audio::SetClamped_4addb0);
NFS_BIND_CODE(0x004addd0, nfs::audio::SetClamped_4addd0);
NFS_DIAGNOSTIC_CODE(0x004addd0, nfs::audio::SetClamped_4addd0);
NFS_BIND_CODE(0x004ade00, nfs::audio::SetClamped_4ade00);
NFS_DIAGNOSTIC_CODE(0x004ade00, nfs::audio::SetClamped_4ade00);
NFS_BIND_CODE(0x004ade30, nfs::audio::SetClamped_4ade30);
NFS_DIAGNOSTIC_CODE(0x004ade30, nfs::audio::SetClamped_4ade30);
NFS_BIND_CODE(0x004ade60, nfs::audio::SetClamped_4ade60);
NFS_DIAGNOSTIC_CODE(0x004ade60, nfs::audio::SetClamped_4ade60);
NFS_BIND_CODE(0x004ade90, nfs::audio::SetClamped_4ade90);
NFS_DIAGNOSTIC_CODE(0x004ade90, nfs::audio::SetClamped_4ade90);
NFS_BIND_CODE(0x004adec0, nfs::audio::SetClamped_4adec0);
NFS_DIAGNOSTIC_CODE(0x004adec0, nfs::audio::SetClamped_4adec0);
NFS_BIND_CODE(0x004adef0, nfs::audio::SetClamped_4adef0);
NFS_DIAGNOSTIC_CODE(0x004adef0, nfs::audio::SetClamped_4adef0);
NFS_BIND_CODE(0x004adf20, nfs::audio::SetClamped_4adf20);
NFS_DIAGNOSTIC_CODE(0x004adf20, nfs::audio::SetClamped_4adf20);
NFS_BIND_CODE(0x004adf50, nfs::audio::SetClamped_4adf50);
NFS_DIAGNOSTIC_CODE(0x004adf50, nfs::audio::SetClamped_4adf50);
NFS_BIND_CODE(0x004d2a70, nfs::audio::SetClamped_4d2a70);
NFS_DIAGNOSTIC_CODE(0x004d2a70, nfs::audio::SetClamped_4d2a70);
NFS_BIND_CODE(0x004d2a90, nfs::audio::SetClamped_4d2a90);
NFS_DIAGNOSTIC_CODE(0x004d2a90, nfs::audio::SetClamped_4d2a90);
NFS_BIND_CODE(0x004d2ac0, nfs::audio::SetClamped_4d2ac0);
NFS_DIAGNOSTIC_CODE(0x004d2ac0, nfs::audio::SetClamped_4d2ac0);
NFS_BIND_CODE(0x004d2af0, nfs::audio::SetClamped_4d2af0);
NFS_DIAGNOSTIC_CODE(0x004d2af0, nfs::audio::SetClamped_4d2af0);
NFS_BIND_CODE(0x004d2b80, nfs::audio::SetClamped_4d2b80);
NFS_DIAGNOSTIC_CODE(0x004d2b80, nfs::audio::SetClamped_4d2b80);
NFS_BIND_CODE(0x004d2bb0, nfs::audio::SetClamped_4d2bb0);
NFS_DIAGNOSTIC_CODE(0x004d2bb0, nfs::audio::SetClamped_4d2bb0);
NFS_BIND_CODE(0x004d2be0, nfs::audio::SetClamped_4d2be0);
NFS_DIAGNOSTIC_CODE(0x004d2be0, nfs::audio::SetClamped_4d2be0);
NFS_BIND_CODE(0x004d2c10, nfs::audio::SetClamped_4d2c10);
NFS_DIAGNOSTIC_CODE(0x004d2c10, nfs::audio::SetClamped_4d2c10);
NFS_BIND_CODE(0x004d2c40, nfs::audio::SetClamped_4d2c40);
NFS_DIAGNOSTIC_CODE(0x004d2c40, nfs::audio::SetClamped_4d2c40);
NFS_BIND_CODE(0x004d2c70, nfs::audio::SetClamped_4d2c70);
NFS_DIAGNOSTIC_CODE(0x004d2c70, nfs::audio::SetClamped_4d2c70);
NFS_BIND_CODE(0x004d2ca0, nfs::audio::SetClamped_4d2ca0);
NFS_DIAGNOSTIC_CODE(0x004d2ca0, nfs::audio::SetClamped_4d2ca0);
NFS_BIND_CODE(0x004d2cf0, nfs::audio::SetClamped_4d2cf0);
NFS_DIAGNOSTIC_CODE(0x004d2cf0, nfs::audio::SetClamped_4d2cf0);
NFS_BIND_CODE(0x004d2d20, nfs::audio::SetClamped_4d2d20);
NFS_DIAGNOSTIC_CODE(0x004d2d20, nfs::audio::SetClamped_4d2d20);
NFS_BIND_CODE(0x004d2d80, nfs::audio::SetClamped_4d2d80);
NFS_DIAGNOSTIC_CODE(0x004d2d80, nfs::audio::SetClamped_4d2d80);
NFS_BIND_CODE(0x004d2e40, nfs::audio::SetClamped_4d2e40);
NFS_DIAGNOSTIC_CODE(0x004d2e40, nfs::audio::SetClamped_4d2e40);
NFS_BIND_CODE(0x004d2e70, nfs::audio::SetClamped_4d2e70);
NFS_DIAGNOSTIC_CODE(0x004d2e70, nfs::audio::SetClamped_4d2e70);
NFS_BIND_CODE(0x004d2ea0, nfs::audio::SetClamped_4d2ea0);
NFS_DIAGNOSTIC_CODE(0x004d2ea0, nfs::audio::SetClamped_4d2ea0);
NFS_BIND_CODE(0x004d2ed0, nfs::audio::SetClamped_4d2ed0);
NFS_DIAGNOSTIC_CODE(0x004d2ed0, nfs::audio::SetClamped_4d2ed0);
NFS_BIND_CODE(0x004d2ef0, nfs::audio::SetClamped_4d2ef0);
NFS_DIAGNOSTIC_CODE(0x004d2ef0, nfs::audio::SetClamped_4d2ef0);
NFS_BIND_CODE(0x004d32a0, nfs::audio::SetClamped_4d32a0);
NFS_DIAGNOSTIC_CODE(0x004d32a0, nfs::audio::SetClamped_4d32a0);
NFS_BIND_CODE(0x004d32c0, nfs::audio::SetClamped_4d32c0);
NFS_DIAGNOSTIC_CODE(0x004d32c0, nfs::audio::SetClamped_4d32c0);
NFS_BIND_CODE(0x004d32e0, nfs::audio::SetClamped_4d32e0);
NFS_DIAGNOSTIC_CODE(0x004d32e0, nfs::audio::SetClamped_4d32e0);
NFS_BIND_CODE(0x004d3310, nfs::audio::SetClamped_4d3310);
NFS_DIAGNOSTIC_CODE(0x004d3310, nfs::audio::SetClamped_4d3310);
NFS_BIND_CODE(0x004d3340, nfs::audio::SetClamped_4d3340);
NFS_DIAGNOSTIC_CODE(0x004d3340, nfs::audio::SetClamped_4d3340);
NFS_BIND_CODE(0x004d33a0, nfs::audio::SetClamped_4d33a0);
NFS_DIAGNOSTIC_CODE(0x004d33a0, nfs::audio::SetClamped_4d33a0);
NFS_BIND_CODE(0x004d3540, nfs::audio::SetClamped_4d3540);
NFS_DIAGNOSTIC_CODE(0x004d3540, nfs::audio::SetClamped_4d3540);
NFS_BIND_CODE(0x004d3560, nfs::audio::SetClamped_4d3560);
NFS_DIAGNOSTIC_CODE(0x004d3560, nfs::audio::SetClamped_4d3560);
NFS_BIND_CODE(0x004d3590, nfs::audio::SetClamped_4d3590);
NFS_DIAGNOSTIC_CODE(0x004d3590, nfs::audio::SetClamped_4d3590);
NFS_BIND_CODE(0x004d35c0, nfs::audio::SetClamped_4d35c0);
NFS_DIAGNOSTIC_CODE(0x004d35c0, nfs::audio::SetClamped_4d35c0);
NFS_BIND_CODE(0x004d3620, nfs::audio::SetClamped_4d3620);
NFS_DIAGNOSTIC_CODE(0x004d3620, nfs::audio::SetClamped_4d3620);
NFS_BIND_CODE(0x004d3650, nfs::audio::SetClamped_4d3650);
NFS_DIAGNOSTIC_CODE(0x004d3650, nfs::audio::SetClamped_4d3650);
NFS_BIND_CODE(0x004d3680, nfs::audio::SetClamped_4d3680);
NFS_DIAGNOSTIC_CODE(0x004d3680, nfs::audio::SetClamped_4d3680);
NFS_BIND_CODE(0x004d36b0, nfs::audio::SetClamped_4d36b0);
NFS_DIAGNOSTIC_CODE(0x004d36b0, nfs::audio::SetClamped_4d36b0);
NFS_BIND_CODE(0x004d3890, nfs::audio::SetClamped_4d3890);
NFS_DIAGNOSTIC_CODE(0x004d3890, nfs::audio::SetClamped_4d3890);
NFS_BIND_CODE(0x004d38b0, nfs::audio::SetClamped_4d38b0);
NFS_DIAGNOSTIC_CODE(0x004d38b0, nfs::audio::SetClamped_4d38b0);
NFS_BIND_CODE(0x004d38e0, nfs::audio::SetClamped_4d38e0);
NFS_DIAGNOSTIC_CODE(0x004d38e0, nfs::audio::SetClamped_4d38e0);
NFS_BIND_CODE(0x004d3910, nfs::audio::SetClamped_4d3910);
NFS_DIAGNOSTIC_CODE(0x004d3910, nfs::audio::SetClamped_4d3910);
NFS_BIND_CODE(0x004d3970, nfs::audio::SetClamped_4d3970);
NFS_DIAGNOSTIC_CODE(0x004d3970, nfs::audio::SetClamped_4d3970);
NFS_BIND_CODE(0x004d39a0, nfs::audio::SetClamped_4d39a0);
NFS_DIAGNOSTIC_CODE(0x004d39a0, nfs::audio::SetClamped_4d39a0);
NFS_BIND_CODE(0x004d39d0, nfs::audio::SetClamped_4d39d0);
NFS_DIAGNOSTIC_CODE(0x004d39d0, nfs::audio::SetClamped_4d39d0);
NFS_BIND_CODE(0x004d3a00, nfs::audio::SetClamped_4d3a00);
NFS_DIAGNOSTIC_CODE(0x004d3a00, nfs::audio::SetClamped_4d3a00);
NFS_BIND_CODE(0x004d3bd0, nfs::audio::SetClamped_4d3bd0);
NFS_DIAGNOSTIC_CODE(0x004d3bd0, nfs::audio::SetClamped_4d3bd0);
NFS_BIND_CODE(0x004d3c00, nfs::audio::SetClamped_4d3c00);
NFS_DIAGNOSTIC_CODE(0x004d3c00, nfs::audio::SetClamped_4d3c00);
NFS_BIND_CODE(0x004d3c30, nfs::audio::SetClamped_4d3c30);
NFS_DIAGNOSTIC_CODE(0x004d3c30, nfs::audio::SetClamped_4d3c30);
NFS_BIND_CODE(0x004d3c60, nfs::audio::SetClamped_4d3c60);
NFS_DIAGNOSTIC_CODE(0x004d3c60, nfs::audio::SetClamped_4d3c60);
NFS_BIND_CODE(0x004d3cc0, nfs::audio::SetClamped_4d3cc0);
NFS_DIAGNOSTIC_CODE(0x004d3cc0, nfs::audio::SetClamped_4d3cc0);
NFS_BIND_CODE(0x004d3cf0, nfs::audio::SetClamped_4d3cf0);
NFS_DIAGNOSTIC_CODE(0x004d3cf0, nfs::audio::SetClamped_4d3cf0);
NFS_BIND_CODE(0x004d3d20, nfs::audio::SetClamped_4d3d20);
NFS_DIAGNOSTIC_CODE(0x004d3d20, nfs::audio::SetClamped_4d3d20);
NFS_BIND_CODE(0x004d3d50, nfs::audio::SetClamped_4d3d50);
NFS_DIAGNOSTIC_CODE(0x004d3d50, nfs::audio::SetClamped_4d3d50);
NFS_BIND_CODE(0x004d3d70, nfs::audio::SetClamped_4d3d70);
NFS_DIAGNOSTIC_CODE(0x004d3d70, nfs::audio::SetClamped_4d3d70);
NFS_BIND_CODE(0x004d3f60, nfs::audio::SetClamped_4d3f60);
NFS_DIAGNOSTIC_CODE(0x004d3f60, nfs::audio::SetClamped_4d3f60);
NFS_BIND_CODE(0x004d3f80, nfs::audio::SetClamped_4d3f80);
NFS_DIAGNOSTIC_CODE(0x004d3f80, nfs::audio::SetClamped_4d3f80);
NFS_BIND_CODE(0x004d3fb0, nfs::audio::SetClamped_4d3fb0);
NFS_DIAGNOSTIC_CODE(0x004d3fb0, nfs::audio::SetClamped_4d3fb0);
NFS_BIND_CODE(0x004d3fe0, nfs::audio::SetClamped_4d3fe0);
NFS_DIAGNOSTIC_CODE(0x004d3fe0, nfs::audio::SetClamped_4d3fe0);
NFS_BIND_CODE(0x004d4010, nfs::audio::SetClamped_4d4010);
NFS_DIAGNOSTIC_CODE(0x004d4010, nfs::audio::SetClamped_4d4010);
NFS_BIND_CODE(0x004d4030, nfs::audio::SetClamped_4d4030);
NFS_DIAGNOSTIC_CODE(0x004d4030, nfs::audio::SetClamped_4d4030);
NFS_BIND_CODE(0x004d4050, nfs::audio::SetClamped_4d4050);
NFS_DIAGNOSTIC_CODE(0x004d4050, nfs::audio::SetClamped_4d4050);
NFS_BIND_CODE(0x004d4080, nfs::audio::SetClamped_4d4080);
NFS_DIAGNOSTIC_CODE(0x004d4080, nfs::audio::SetClamped_4d4080);
NFS_BIND_CODE(0x004d40b0, nfs::audio::SetClamped_4d40b0);
NFS_DIAGNOSTIC_CODE(0x004d40b0, nfs::audio::SetClamped_4d40b0);
NFS_BIND_CODE(0x004d40e0, nfs::audio::SetClamped_4d40e0);
NFS_DIAGNOSTIC_CODE(0x004d40e0, nfs::audio::SetClamped_4d40e0);
NFS_BIND_CODE(0x004d4110, nfs::audio::SetClamped_4d4110);
NFS_DIAGNOSTIC_CODE(0x004d4110, nfs::audio::SetClamped_4d4110);
NFS_BIND_CODE(0x004d4320, nfs::audio::SetClamped_4d4320);
NFS_DIAGNOSTIC_CODE(0x004d4320, nfs::audio::SetClamped_4d4320);
NFS_BIND_CODE(0x004d4340, nfs::audio::SetClamped_4d4340);
NFS_DIAGNOSTIC_CODE(0x004d4340, nfs::audio::SetClamped_4d4340);
NFS_BIND_CODE(0x004d4370, nfs::audio::SetClamped_4d4370);
NFS_DIAGNOSTIC_CODE(0x004d4370, nfs::audio::SetClamped_4d4370);
NFS_BIND_CODE(0x004d43a0, nfs::audio::SetClamped_4d43a0);
NFS_DIAGNOSTIC_CODE(0x004d43a0, nfs::audio::SetClamped_4d43a0);
NFS_BIND_CODE(0x004d43d0, nfs::audio::SetClamped_4d43d0);
NFS_DIAGNOSTIC_CODE(0x004d43d0, nfs::audio::SetClamped_4d43d0);
NFS_BIND_CODE(0x004d43f0, nfs::audio::SetClamped_4d43f0);
NFS_DIAGNOSTIC_CODE(0x004d43f0, nfs::audio::SetClamped_4d43f0);
NFS_BIND_CODE(0x004d4410, nfs::audio::SetClamped_4d4410);
NFS_DIAGNOSTIC_CODE(0x004d4410, nfs::audio::SetClamped_4d4410);
NFS_BIND_CODE(0x004d4440, nfs::audio::SetClamped_4d4440);
NFS_DIAGNOSTIC_CODE(0x004d4440, nfs::audio::SetClamped_4d4440);
NFS_BIND_CODE(0x004d4470, nfs::audio::SetClamped_4d4470);
NFS_DIAGNOSTIC_CODE(0x004d4470, nfs::audio::SetClamped_4d4470);
NFS_BIND_CODE(0x004d44a0, nfs::audio::SetClamped_4d44a0);
NFS_DIAGNOSTIC_CODE(0x004d44a0, nfs::audio::SetClamped_4d44a0);
NFS_BIND_CODE(0x004d44d0, nfs::audio::SetClamped_4d44d0);
NFS_DIAGNOSTIC_CODE(0x004d44d0, nfs::audio::SetClamped_4d44d0);
NFS_BIND_CODE(0x004d46e0, nfs::audio::SetClamped_4d46e0);
NFS_DIAGNOSTIC_CODE(0x004d46e0, nfs::audio::SetClamped_4d46e0);
NFS_BIND_CODE(0x004d4700, nfs::audio::SetClamped_4d4700);
NFS_DIAGNOSTIC_CODE(0x004d4700, nfs::audio::SetClamped_4d4700);
NFS_BIND_CODE(0x004d4730, nfs::audio::SetClamped_4d4730);
NFS_DIAGNOSTIC_CODE(0x004d4730, nfs::audio::SetClamped_4d4730);
NFS_BIND_CODE(0x004d4760, nfs::audio::SetClamped_4d4760);
NFS_DIAGNOSTIC_CODE(0x004d4760, nfs::audio::SetClamped_4d4760);
NFS_BIND_CODE(0x004d4790, nfs::audio::SetClamped_4d4790);
NFS_DIAGNOSTIC_CODE(0x004d4790, nfs::audio::SetClamped_4d4790);
NFS_BIND_CODE(0x004d47b0, nfs::audio::SetClamped_4d47b0);
NFS_DIAGNOSTIC_CODE(0x004d47b0, nfs::audio::SetClamped_4d47b0);
NFS_BIND_CODE(0x004d47e0, nfs::audio::SetClamped_4d47e0);
NFS_DIAGNOSTIC_CODE(0x004d47e0, nfs::audio::SetClamped_4d47e0);
NFS_BIND_CODE(0x004d4810, nfs::audio::SetClamped_4d4810);
NFS_DIAGNOSTIC_CODE(0x004d4810, nfs::audio::SetClamped_4d4810);
NFS_BIND_CODE(0x004d4840, nfs::audio::SetClamped_4d4840);
NFS_DIAGNOSTIC_CODE(0x004d4840, nfs::audio::SetClamped_4d4840);
NFS_BIND_CODE(0x004d49f0, nfs::audio::SetClamped_4d49f0);
NFS_DIAGNOSTIC_CODE(0x004d49f0, nfs::audio::SetClamped_4d49f0);
NFS_BIND_CODE(0x004d4a20, nfs::audio::SetClamped_4d4a20);
NFS_DIAGNOSTIC_CODE(0x004d4a20, nfs::audio::SetClamped_4d4a20);
NFS_BIND_CODE(0x004d4a50, nfs::audio::SetClamped_4d4a50);
NFS_DIAGNOSTIC_CODE(0x004d4a50, nfs::audio::SetClamped_4d4a50);
NFS_BIND_CODE(0x004d4a80, nfs::audio::SetClamped_4d4a80);
NFS_DIAGNOSTIC_CODE(0x004d4a80, nfs::audio::SetClamped_4d4a80);
NFS_BIND_CODE(0x004d4ab0, nfs::audio::SetClamped_4d4ab0);
NFS_DIAGNOSTIC_CODE(0x004d4ab0, nfs::audio::SetClamped_4d4ab0);
NFS_BIND_CODE(0x004d4ae0, nfs::audio::SetClamped_4d4ae0);
NFS_DIAGNOSTIC_CODE(0x004d4ae0, nfs::audio::SetClamped_4d4ae0);
NFS_BIND_CODE(0x004d4b10, nfs::audio::SetClamped_4d4b10);
NFS_DIAGNOSTIC_CODE(0x004d4b10, nfs::audio::SetClamped_4d4b10);
NFS_BIND_CODE(0x004d4b40, nfs::audio::SetClamped_4d4b40);
NFS_DIAGNOSTIC_CODE(0x004d4b40, nfs::audio::SetClamped_4d4b40);
NFS_BIND_CODE(0x004d4b60, nfs::audio::SetClamped_4d4b60);
NFS_DIAGNOSTIC_CODE(0x004d4b60, nfs::audio::SetClamped_4d4b60);
NFS_BIND_CODE(0x004d4b90, nfs::audio::SetClamped_4d4b90);
NFS_DIAGNOSTIC_CODE(0x004d4b90, nfs::audio::SetClamped_4d4b90);
NFS_BIND_CODE(0x004d4bc0, nfs::audio::SetClamped_4d4bc0);
NFS_DIAGNOSTIC_CODE(0x004d4bc0, nfs::audio::SetClamped_4d4bc0);
NFS_BIND_CODE(0x004d4bf0, nfs::audio::SetClamped_4d4bf0);
NFS_DIAGNOSTIC_CODE(0x004d4bf0, nfs::audio::SetClamped_4d4bf0);
NFS_BIND_CODE(0x004d4c20, nfs::audio::SetClamped_4d4c20);
NFS_DIAGNOSTIC_CODE(0x004d4c20, nfs::audio::SetClamped_4d4c20);
NFS_BIND_CODE(0x004d4c50, nfs::audio::SetClamped_4d4c50);
NFS_DIAGNOSTIC_CODE(0x004d4c50, nfs::audio::SetClamped_4d4c50);
NFS_BIND_CODE(0x004d4ea0, nfs::audio::SetClamped_4d4ea0);
NFS_DIAGNOSTIC_CODE(0x004d4ea0, nfs::audio::SetClamped_4d4ea0);
NFS_BIND_CODE(0x004d4f30, nfs::audio::SetClamped_4d4f30);
NFS_DIAGNOSTIC_CODE(0x004d4f30, nfs::audio::SetClamped_4d4f30);
NFS_BIND_CODE(0x004d5090, nfs::audio::SetClamped_4d5090);
NFS_DIAGNOSTIC_CODE(0x004d5090, nfs::audio::SetClamped_4d5090);
NFS_BIND_CODE(0x004d50b0, nfs::audio::SetClamped_4d50b0);
NFS_DIAGNOSTIC_CODE(0x004d50b0, nfs::audio::SetClamped_4d50b0);
NFS_BIND_CODE(0x004d5110, nfs::audio::SetClamped_4d5110);
NFS_DIAGNOSTIC_CODE(0x004d5110, nfs::audio::SetClamped_4d5110);
NFS_BIND_CODE(0x004d5140, nfs::audio::SetClamped_4d5140);
NFS_DIAGNOSTIC_CODE(0x004d5140, nfs::audio::SetClamped_4d5140);
NFS_BIND_CODE(0x004d5170, nfs::audio::SetClamped_4d5170);
NFS_DIAGNOSTIC_CODE(0x004d5170, nfs::audio::SetClamped_4d5170);
NFS_BIND_CODE(0x004d51a0, nfs::audio::SetClamped_4d51a0);
NFS_DIAGNOSTIC_CODE(0x004d51a0, nfs::audio::SetClamped_4d51a0);
NFS_BIND_CODE(0x004d51d0, nfs::audio::SetClamped_4d51d0);
NFS_DIAGNOSTIC_CODE(0x004d51d0, nfs::audio::SetClamped_4d51d0);
NFS_BIND_CODE(0x004d5200, nfs::audio::SetClamped_4d5200);
NFS_DIAGNOSTIC_CODE(0x004d5200, nfs::audio::SetClamped_4d5200);
NFS_BIND_CODE(0x004d53e0, nfs::audio::SetClamped_4d53e0);
NFS_DIAGNOSTIC_CODE(0x004d53e0, nfs::audio::SetClamped_4d53e0);
NFS_BIND_CODE(0x004d5400, nfs::audio::SetClamped_4d5400);
NFS_DIAGNOSTIC_CODE(0x004d5400, nfs::audio::SetClamped_4d5400);
NFS_BIND_CODE(0x004d5460, nfs::audio::SetClamped_4d5460);
NFS_DIAGNOSTIC_CODE(0x004d5460, nfs::audio::SetClamped_4d5460);
NFS_BIND_CODE(0x004d5490, nfs::audio::SetClamped_4d5490);
NFS_DIAGNOSTIC_CODE(0x004d5490, nfs::audio::SetClamped_4d5490);
NFS_BIND_CODE(0x004d54c0, nfs::audio::SetClamped_4d54c0);
NFS_DIAGNOSTIC_CODE(0x004d54c0, nfs::audio::SetClamped_4d54c0);
NFS_BIND_CODE(0x004d54f0, nfs::audio::SetClamped_4d54f0);
NFS_DIAGNOSTIC_CODE(0x004d54f0, nfs::audio::SetClamped_4d54f0);
NFS_BIND_CODE(0x004d5520, nfs::audio::SetClamped_4d5520);
NFS_DIAGNOSTIC_CODE(0x004d5520, nfs::audio::SetClamped_4d5520);
NFS_BIND_CODE(0x004d62c0, nfs::audio::SetClamped_4d62c0);
NFS_DIAGNOSTIC_CODE(0x004d62c0, nfs::audio::SetClamped_4d62c0);
NFS_BIND_CODE(0x004d6320, nfs::audio::SetClamped_4d6320);
NFS_DIAGNOSTIC_CODE(0x004d6320, nfs::audio::SetClamped_4d6320);
NFS_BIND_CODE(0x004d6350, nfs::audio::SetClamped_4d6350);
NFS_DIAGNOSTIC_CODE(0x004d6350, nfs::audio::SetClamped_4d6350);
NFS_BIND_CODE(0x004d6380, nfs::audio::SetClamped_4d6380);
NFS_DIAGNOSTIC_CODE(0x004d6380, nfs::audio::SetClamped_4d6380);
NFS_BIND_CODE(0x004d63a0, nfs::audio::SetClamped_4d63a0);
NFS_DIAGNOSTIC_CODE(0x004d63a0, nfs::audio::SetClamped_4d63a0);
NFS_BIND_CODE(0x004d63d0, nfs::audio::SetClamped_4d63d0);
NFS_DIAGNOSTIC_CODE(0x004d63d0, nfs::audio::SetClamped_4d63d0);
NFS_BIND_CODE(0x004d6400, nfs::audio::SetClamped_4d6400);
NFS_DIAGNOSTIC_CODE(0x004d6400, nfs::audio::SetClamped_4d6400);
NFS_BIND_CODE(0x004d6430, nfs::audio::SetClamped_4d6430);
NFS_DIAGNOSTIC_CODE(0x004d6430, nfs::audio::SetClamped_4d6430);
NFS_BIND_CODE(0x004d65f0, nfs::audio::SetClamped_4d65f0);
NFS_DIAGNOSTIC_CODE(0x004d65f0, nfs::audio::SetClamped_4d65f0);
NFS_BIND_CODE(0x004d6610, nfs::audio::SetClamped_4d6610);
NFS_DIAGNOSTIC_CODE(0x004d6610, nfs::audio::SetClamped_4d6610);
NFS_BIND_CODE(0x004d6640, nfs::audio::SetClamped_4d6640);
NFS_DIAGNOSTIC_CODE(0x004d6640, nfs::audio::SetClamped_4d6640);
NFS_BIND_CODE(0x004d6670, nfs::audio::SetClamped_4d6670);
NFS_DIAGNOSTIC_CODE(0x004d6670, nfs::audio::SetClamped_4d6670);
NFS_BIND_CODE(0x004d6690, nfs::audio::SetClamped_4d6690);
NFS_DIAGNOSTIC_CODE(0x004d6690, nfs::audio::SetClamped_4d6690);
NFS_BIND_CODE(0x004d66c0, nfs::audio::SetClamped_4d66c0);
NFS_DIAGNOSTIC_CODE(0x004d66c0, nfs::audio::SetClamped_4d66c0);
NFS_BIND_CODE(0x004d66f0, nfs::audio::SetClamped_4d66f0);
NFS_DIAGNOSTIC_CODE(0x004d66f0, nfs::audio::SetClamped_4d66f0);
NFS_BIND_CODE(0x004d6720, nfs::audio::SetClamped_4d6720);
NFS_DIAGNOSTIC_CODE(0x004d6720, nfs::audio::SetClamped_4d6720);
NFS_BIND_CODE(0x004d6750, nfs::audio::SetClamped_4d6750);
NFS_DIAGNOSTIC_CODE(0x004d6750, nfs::audio::SetClamped_4d6750);
NFS_BIND_CODE(0x004d6920, nfs::audio::SetClamped_4d6920);
NFS_DIAGNOSTIC_CODE(0x004d6920, nfs::audio::SetClamped_4d6920);
NFS_BIND_CODE(0x004d6950, nfs::audio::SetClamped_4d6950);
NFS_DIAGNOSTIC_CODE(0x004d6950, nfs::audio::SetClamped_4d6950);
NFS_BIND_CODE(0x004d6980, nfs::audio::SetClamped_4d6980);
NFS_DIAGNOSTIC_CODE(0x004d6980, nfs::audio::SetClamped_4d6980);
NFS_BIND_CODE(0x004d69a0, nfs::audio::SetClamped_4d69a0);
NFS_DIAGNOSTIC_CODE(0x004d69a0, nfs::audio::SetClamped_4d69a0);
NFS_BIND_CODE(0x004d69d0, nfs::audio::SetClamped_4d69d0);
NFS_DIAGNOSTIC_CODE(0x004d69d0, nfs::audio::SetClamped_4d69d0);
NFS_BIND_CODE(0x004d6a00, nfs::audio::SetClamped_4d6a00);
NFS_DIAGNOSTIC_CODE(0x004d6a00, nfs::audio::SetClamped_4d6a00);
NFS_BIND_CODE(0x004d6a30, nfs::audio::SetClamped_4d6a30);
NFS_DIAGNOSTIC_CODE(0x004d6a30, nfs::audio::SetClamped_4d6a30);
NFS_BIND_CODE(0x004d6a60, nfs::audio::SetClamped_4d6a60);
NFS_DIAGNOSTIC_CODE(0x004d6a60, nfs::audio::SetClamped_4d6a60);
NFS_BIND_CODE(0x004d6c20, nfs::audio::SetClamped_4d6c20);
NFS_DIAGNOSTIC_CODE(0x004d6c20, nfs::audio::SetClamped_4d6c20);
NFS_BIND_CODE(0x004d6c40, nfs::audio::SetClamped_4d6c40);
NFS_DIAGNOSTIC_CODE(0x004d6c40, nfs::audio::SetClamped_4d6c40);
NFS_BIND_CODE(0x004d6c70, nfs::audio::SetClamped_4d6c70);
NFS_DIAGNOSTIC_CODE(0x004d6c70, nfs::audio::SetClamped_4d6c70);
NFS_BIND_CODE(0x004d6ca0, nfs::audio::SetClamped_4d6ca0);
NFS_DIAGNOSTIC_CODE(0x004d6ca0, nfs::audio::SetClamped_4d6ca0);
NFS_BIND_CODE(0x004d6cd0, nfs::audio::SetClamped_4d6cd0);
NFS_DIAGNOSTIC_CODE(0x004d6cd0, nfs::audio::SetClamped_4d6cd0);
NFS_BIND_CODE(0x004d6cf0, nfs::audio::SetClamped_4d6cf0);
NFS_DIAGNOSTIC_CODE(0x004d6cf0, nfs::audio::SetClamped_4d6cf0);
NFS_BIND_CODE(0x004d6e60, nfs::audio::SetClamped_4d6e60);
NFS_DIAGNOSTIC_CODE(0x004d6e60, nfs::audio::SetClamped_4d6e60);
NFS_BIND_CODE(0x004d6e90, nfs::audio::SetClamped_4d6e90);
NFS_DIAGNOSTIC_CODE(0x004d6e90, nfs::audio::SetClamped_4d6e90);
NFS_BIND_CODE(0x004d6ec0, nfs::audio::SetClamped_4d6ec0);
NFS_DIAGNOSTIC_CODE(0x004d6ec0, nfs::audio::SetClamped_4d6ec0);
NFS_BIND_CODE(0x004d6ef0, nfs::audio::SetClamped_4d6ef0);
NFS_DIAGNOSTIC_CODE(0x004d6ef0, nfs::audio::SetClamped_4d6ef0);
NFS_BIND_CODE(0x004d6f20, nfs::audio::SetClamped_4d6f20);
NFS_DIAGNOSTIC_CODE(0x004d6f20, nfs::audio::SetClamped_4d6f20);
NFS_BIND_CODE(0x004d6f70, nfs::audio::SetClamped_4d6f70);
NFS_DIAGNOSTIC_CODE(0x004d6f70, nfs::audio::SetClamped_4d6f70);
NFS_BIND_CODE(0x004d6fa0, nfs::audio::SetClamped_4d6fa0);
NFS_DIAGNOSTIC_CODE(0x004d6fa0, nfs::audio::SetClamped_4d6fa0);
NFS_BIND_CODE(0x004d6fd0, nfs::audio::SetClamped_4d6fd0);
NFS_DIAGNOSTIC_CODE(0x004d6fd0, nfs::audio::SetClamped_4d6fd0);
NFS_BIND_CODE(0x004d7000, nfs::audio::SetClamped_4d7000);
NFS_DIAGNOSTIC_CODE(0x004d7000, nfs::audio::SetClamped_4d7000);
NFS_BIND_CODE(0x004d7030, nfs::audio::SetClamped_4d7030);
NFS_DIAGNOSTIC_CODE(0x004d7030, nfs::audio::SetClamped_4d7030);
NFS_BIND_CODE(0x004d7060, nfs::audio::SetClamped_4d7060);
NFS_DIAGNOSTIC_CODE(0x004d7060, nfs::audio::SetClamped_4d7060);
NFS_BIND_CODE(0x004d7100, nfs::audio::SetClamped_4d7100);
NFS_DIAGNOSTIC_CODE(0x004d7100, nfs::audio::SetClamped_4d7100);
NFS_BIND_CODE(0x004d71b0, nfs::audio::SetClamped_4d71b0);
NFS_DIAGNOSTIC_CODE(0x004d71b0, nfs::audio::SetClamped_4d71b0);
NFS_BIND_CODE(0x004d71e0, nfs::audio::SetClamped_4d71e0);
NFS_DIAGNOSTIC_CODE(0x004d71e0, nfs::audio::SetClamped_4d71e0);
NFS_BIND_CODE(0x004d7210, nfs::audio::SetClamped_4d7210);
NFS_DIAGNOSTIC_CODE(0x004d7210, nfs::audio::SetClamped_4d7210);
NFS_BIND_CODE(0x004d7240, nfs::audio::SetClamped_4d7240);
NFS_DIAGNOSTIC_CODE(0x004d7240, nfs::audio::SetClamped_4d7240);
NFS_BIND_CODE(0x004d7270, nfs::audio::SetClamped_4d7270);
NFS_DIAGNOSTIC_CODE(0x004d7270, nfs::audio::SetClamped_4d7270);
NFS_BIND_CODE(0x004d75c0, nfs::audio::SetClamped_4d75c0);
NFS_DIAGNOSTIC_CODE(0x004d75c0, nfs::audio::SetClamped_4d75c0);
NFS_BIND_CODE(0x004d7620, nfs::audio::SetClamped_4d7620);
NFS_DIAGNOSTIC_CODE(0x004d7620, nfs::audio::SetClamped_4d7620);
NFS_BIND_CODE(0x004d7640, nfs::audio::Csis_FX_Helicopter_SetHELI_Volume);
NFS_DIAGNOSTIC_CODE(0x004d7640, nfs::audio::Csis_FX_Helicopter_SetHELI_Volume);
NFS_BIND_CODE(0x004d7670, nfs::audio::Csis_FX_Helicopter_SetHELI_Azmuth);
NFS_DIAGNOSTIC_CODE(0x004d7670, nfs::audio::Csis_FX_Helicopter_SetHELI_Azmuth);
NFS_BIND_CODE(0x004d76a0, nfs::audio::Csis_FX_Helicopter_SetHELI_Speed);
NFS_DIAGNOSTIC_CODE(0x004d76a0, nfs::audio::Csis_FX_Helicopter_SetHELI_Speed);
NFS_BIND_CODE(0x004d7700, nfs::audio::SetClamped_4d7700);
NFS_DIAGNOSTIC_CODE(0x004d7700, nfs::audio::SetClamped_4d7700);
NFS_BIND_CODE(0x004d7730, nfs::audio::SetClamped_4d7730);
NFS_DIAGNOSTIC_CODE(0x004d7730, nfs::audio::SetClamped_4d7730);
NFS_BIND_CODE(0x004d7760, nfs::audio::Csis_FX_Helicopter_SetHELI_FX_Dry);
NFS_DIAGNOSTIC_CODE(0x004d7760, nfs::audio::Csis_FX_Helicopter_SetHELI_FX_Dry);
NFS_BIND_CODE(0x004d7790, nfs::audio::SetClamped_4d7790);
NFS_DIAGNOSTIC_CODE(0x004d7790, nfs::audio::SetClamped_4d7790);
NFS_BIND_CODE(0x004d77c0, nfs::audio::Csis_FX_Helicopter_SetHELI_Rotation);
NFS_DIAGNOSTIC_CODE(0x004d77c0, nfs::audio::Csis_FX_Helicopter_SetHELI_Rotation);
NFS_BIND_CODE(0x004d79d0, nfs::audio::SetClamped_4d79d0);
NFS_DIAGNOSTIC_CODE(0x004d79d0, nfs::audio::SetClamped_4d79d0);
NFS_BIND_CODE(0x004d7a20, nfs::audio::SetClamped_4d7a20);
NFS_DIAGNOSTIC_CODE(0x004d7a20, nfs::audio::SetClamped_4d7a20);
NFS_BIND_CODE(0x004d7ab0, nfs::audio::SetClamped_4d7ab0);
NFS_DIAGNOSTIC_CODE(0x004d7ab0, nfs::audio::SetClamped_4d7ab0);
NFS_BIND_CODE(0x004d7ad0, nfs::audio::SetClamped_4d7ad0);
NFS_DIAGNOSTIC_CODE(0x004d7ad0, nfs::audio::SetClamped_4d7ad0);
NFS_BIND_CODE(0x004d7b00, nfs::audio::SetClamped_4d7b00);
NFS_DIAGNOSTIC_CODE(0x004d7b00, nfs::audio::SetClamped_4d7b00);
NFS_BIND_CODE(0x004d7b30, nfs::audio::SetClamped_4d7b30);
NFS_DIAGNOSTIC_CODE(0x004d7b30, nfs::audio::SetClamped_4d7b30);
NFS_BIND_CODE(0x004d7b60, nfs::audio::SetClamped_4d7b60);
NFS_DIAGNOSTIC_CODE(0x004d7b60, nfs::audio::SetClamped_4d7b60);
NFS_BIND_CODE(0x004d7d60, nfs::audio::SetClamped_4d7d60);
NFS_DIAGNOSTIC_CODE(0x004d7d60, nfs::audio::SetClamped_4d7d60);
NFS_BIND_CODE(0x004d7d90, nfs::audio::SetClamped_4d7d90);
NFS_DIAGNOSTIC_CODE(0x004d7d90, nfs::audio::SetClamped_4d7d90);
NFS_BIND_CODE(0x004d7e20, nfs::audio::SetClamped_4d7e20);
NFS_DIAGNOSTIC_CODE(0x004d7e20, nfs::audio::SetClamped_4d7e20);
NFS_BIND_CODE(0x004d7e40, nfs::audio::SetClamped_4d7e40);
NFS_DIAGNOSTIC_CODE(0x004d7e40, nfs::audio::SetClamped_4d7e40);
NFS_BIND_CODE(0x004d7e70, nfs::audio::SetClamped_4d7e70);
NFS_DIAGNOSTIC_CODE(0x004d7e70, nfs::audio::SetClamped_4d7e70);
NFS_BIND_CODE(0x004d7e90, nfs::audio::SetClamped_4d7e90);
NFS_DIAGNOSTIC_CODE(0x004d7e90, nfs::audio::SetClamped_4d7e90);
NFS_BIND_CODE(0x004d8050, nfs::audio::SetClamped_4d8050);
NFS_DIAGNOSTIC_CODE(0x004d8050, nfs::audio::SetClamped_4d8050);
NFS_BIND_CODE(0x004d8080, nfs::audio::SetClamped_4d8080);
NFS_DIAGNOSTIC_CODE(0x004d8080, nfs::audio::SetClamped_4d8080);
NFS_BIND_CODE(0x004d8110, nfs::audio::SetClamped_4d8110);
NFS_DIAGNOSTIC_CODE(0x004d8110, nfs::audio::SetClamped_4d8110);
NFS_BIND_CODE(0x004d8140, nfs::audio::SetClamped_4d8140);
NFS_DIAGNOSTIC_CODE(0x004d8140, nfs::audio::SetClamped_4d8140);
NFS_BIND_CODE(0x004d82c0, nfs::audio::SetClamped_4d82c0);
NFS_DIAGNOSTIC_CODE(0x004d82c0, nfs::audio::SetClamped_4d82c0);
NFS_BIND_CODE(0x004d82f0, nfs::audio::SetClamped_4d82f0);
NFS_DIAGNOSTIC_CODE(0x004d82f0, nfs::audio::SetClamped_4d82f0);
NFS_BIND_CODE(0x004d8320, nfs::audio::SetClamped_4d8320);
NFS_DIAGNOSTIC_CODE(0x004d8320, nfs::audio::SetClamped_4d8320);
NFS_BIND_CODE(0x004d8350, nfs::audio::SetClamped_4d8350);
NFS_DIAGNOSTIC_CODE(0x004d8350, nfs::audio::SetClamped_4d8350);
NFS_BIND_CODE(0x004d8370, nfs::audio::SetClamped_4d8370);
NFS_DIAGNOSTIC_CODE(0x004d8370, nfs::audio::SetClamped_4d8370);
NFS_BIND_CODE(0x004d8390, nfs::audio::SetClamped_4d8390);
NFS_DIAGNOSTIC_CODE(0x004d8390, nfs::audio::SetClamped_4d8390);
NFS_BIND_CODE(0x004d83c0, nfs::audio::SetClamped_4d83c0);
NFS_DIAGNOSTIC_CODE(0x004d83c0, nfs::audio::SetClamped_4d83c0);
NFS_BIND_CODE(0x004d83f0, nfs::audio::SetClamped_4d83f0);
NFS_DIAGNOSTIC_CODE(0x004d83f0, nfs::audio::SetClamped_4d83f0);
NFS_BIND_CODE(0x004d8420, nfs::audio::SetClamped_4d8420);
NFS_DIAGNOSTIC_CODE(0x004d8420, nfs::audio::SetClamped_4d8420);
NFS_BIND_CODE(0x004d85d0, nfs::audio::SetClamped_4d85d0);
NFS_DIAGNOSTIC_CODE(0x004d85d0, nfs::audio::SetClamped_4d85d0);
NFS_BIND_CODE(0x004d85f0, nfs::audio::SetClamped_4d85f0);
NFS_DIAGNOSTIC_CODE(0x004d85f0, nfs::audio::SetClamped_4d85f0);
NFS_BIND_CODE(0x004d8620, nfs::audio::SetClamped_4d8620);
NFS_DIAGNOSTIC_CODE(0x004d8620, nfs::audio::SetClamped_4d8620);
NFS_BIND_CODE(0x004d8650, nfs::audio::SetClamped_4d8650);
NFS_DIAGNOSTIC_CODE(0x004d8650, nfs::audio::SetClamped_4d8650);
NFS_BIND_CODE(0x004d8680, nfs::audio::SetClamped_4d8680);
NFS_DIAGNOSTIC_CODE(0x004d8680, nfs::audio::SetClamped_4d8680);
NFS_BIND_CODE(0x004d86b0, nfs::audio::SetClamped_4d86b0);
NFS_DIAGNOSTIC_CODE(0x004d86b0, nfs::audio::SetClamped_4d86b0);
