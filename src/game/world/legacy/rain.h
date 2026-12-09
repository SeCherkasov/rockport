#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

// Rain, as its methods read it. Offsets and types are from the bodies at
// 0x0073C6B0, 0x00749FB0, 0x0074ACC0, 0x00757770; the size is not proven,
// so it is not asserted.
// +0x33E4, +0x33EC are from the body at 0x0074AB20.
// Reset storage words and byte runs are from 0x00749DC0; their bit patterns
// do not establish a floating-point type or a bound on the selected write.
struct Rain {
    static void NFS_THISCALL UpdateFrame(Rain* rain);
    static void NFS_THISCALL StoreDriftAngle(Rain* rain, int slot, float factor);
    static unsigned SetIntensityOverrideBits(unsigned intensityBits);

private:
    class FrameUpdate;

public:
    unsigned char pad_0[0x234];
    int field_234;
    int field_238;
    int field_23c;
    int field_240;
    void* field_244;
    unsigned char pad_248[0x38];
    unsigned field_280;
    unsigned char pad_284[0x4];
    void* field_288;
    unsigned field_28c;
    unsigned field_290;
    unsigned char pad_294[0x3144];
    unsigned field_33d8;
    unsigned char pad_33dc[0x4];
    int field_33e0;
    int field_33e4;
    int field_33e8;
    float field_33ec;
    unsigned char pad_33f0[0x4];
    float field_33f4;
    float field_33f8;
    float field_33fc;
    float field_3400;
    void* field_3404;
    unsigned char pad_3408[0x18];
    float field_3420;
    float field_3424;
    float field_3428;
    unsigned char pad_342c[0x14];
    float field_3440;
    float field_3444;
    float field_3448;
    unsigned char pad_344c[0x14];
    float field_3460;
    unsigned char pad_3464[0x4];
    int field_3468;
    unsigned char pad_346c[0x38];
    int field_34a4;
    unsigned field_34a8;
    unsigned field_34ac;
    unsigned field_34b0;
    float field_34b4;
    float field_34b8;
    float field_34bc;
    float field_34c0;
    unsigned char pad_34c4[0x4c];
    unsigned field_3510;
    unsigned field_3514;
    unsigned field_3518;
    unsigned field_351c;
    unsigned field_3520;
    unsigned field_3524;
    unsigned field_3528;
    unsigned field_352c;
    unsigned char pad_3530[0x20];
    unsigned field_3550;
    unsigned char field_3554[0xc];
    unsigned char pad_3560[0x50];
    unsigned field_35b0;
    unsigned field_35b4;
    unsigned field_35b8;
    unsigned field_35bc;
    unsigned field_35c0;
    unsigned field_35c4;
    unsigned field_35c8;
    unsigned field_35cc;
    unsigned char pad_35d0[0x20];
    unsigned char field_35f0[0x10];
    unsigned char pad_3600[0x40];
    float field_3640;
    float field_3644;
    float field_3648;
    float field_364c;
    unsigned char pad_3650[0x40];
    float field_3690;
    unsigned char pad_3694[0xc];
    unsigned field_36a0;
    unsigned field_36a4;
    unsigned field_36a8;
    unsigned char pad_36ac[0x184];
    float field_3830;
    float field_3834;
    float field_3838;
    unsigned char pad_383c[0x4];
    float field_3840;
    float field_3844;
    float field_3848;
    unsigned char pad_384c[0x4];
    unsigned field_3850;
    unsigned field_3854;
    unsigned field_3858;
    unsigned char pad_385c[0x4];
    unsigned field_3860;
    unsigned field_3864;
    unsigned field_3868;
    unsigned char pad_386c[0x4];
    float field_3870;
};

static_assert(offsetof(Rain, field_280) == 0x280);
static_assert(offsetof(Rain, field_28c) == 0x28c);
static_assert(offsetof(Rain, field_290) == 0x290);
static_assert(offsetof(Rain, field_33d8) == 0x33d8);
static_assert(offsetof(Rain, field_34a8) == 0x34a8);
static_assert(offsetof(Rain, field_34ac) == 0x34ac);
static_assert(offsetof(Rain, field_34b0) == 0x34b0);
static_assert(offsetof(Rain, field_3510) == 0x3510);
static_assert(offsetof(Rain, field_3514) == 0x3514);
static_assert(offsetof(Rain, field_3518) == 0x3518);
static_assert(offsetof(Rain, field_351c) == 0x351c);
static_assert(offsetof(Rain, field_3520) == 0x3520);
static_assert(offsetof(Rain, field_3524) == 0x3524);
static_assert(offsetof(Rain, field_3528) == 0x3528);
static_assert(offsetof(Rain, field_352c) == 0x352c);
static_assert(offsetof(Rain, field_3554) == 0x3554);
static_assert(offsetof(Rain, field_35b0) == 0x35b0);
static_assert(offsetof(Rain, field_35b4) == 0x35b4);
static_assert(offsetof(Rain, field_35b8) == 0x35b8);
static_assert(offsetof(Rain, field_35bc) == 0x35bc);
static_assert(offsetof(Rain, field_35c0) == 0x35c0);
static_assert(offsetof(Rain, field_35c4) == 0x35c4);
static_assert(offsetof(Rain, field_35c8) == 0x35c8);
static_assert(offsetof(Rain, field_35cc) == 0x35cc);
static_assert(offsetof(Rain, field_35f0) == 0x35f0);
static_assert(offsetof(Rain, field_36a0) == 0x36a0);
static_assert(offsetof(Rain, field_36a4) == 0x36a4);
static_assert(offsetof(Rain, field_36a8) == 0x36a8);

static_assert(offsetof(Rain, field_234) == 0x234);
static_assert(offsetof(Rain, field_238) == 0x238);
static_assert(offsetof(Rain, field_23c) == 0x23c);
static_assert(offsetof(Rain, field_240) == 0x240);
static_assert(offsetof(Rain, field_244) == 0x244);
static_assert(offsetof(Rain, field_288) == 0x288);
static_assert(offsetof(Rain, field_33e0) == 0x33e0);
static_assert(offsetof(Rain, field_33e4) == 0x33e4);
static_assert(offsetof(Rain, field_33e8) == 0x33e8);
static_assert(offsetof(Rain, field_33ec) == 0x33ec);
static_assert(offsetof(Rain, field_33f4) == 0x33f4);
static_assert(offsetof(Rain, field_33f8) == 0x33f8);
static_assert(offsetof(Rain, field_33fc) == 0x33fc);
static_assert(offsetof(Rain, field_3400) == 0x3400);
static_assert(offsetof(Rain, field_3404) == 0x3404);
static_assert(offsetof(Rain, field_3420) == 0x3420);
static_assert(offsetof(Rain, field_3424) == 0x3424);
static_assert(offsetof(Rain, field_3428) == 0x3428);
static_assert(offsetof(Rain, field_3440) == 0x3440);
static_assert(offsetof(Rain, field_3444) == 0x3444);
static_assert(offsetof(Rain, field_3448) == 0x3448);
static_assert(offsetof(Rain, field_3460) == 0x3460);
static_assert(offsetof(Rain, field_3468) == 0x3468);
static_assert(offsetof(Rain, field_34a4) == 0x34a4);
static_assert(offsetof(Rain, field_34b4) == 0x34b4);
static_assert(offsetof(Rain, field_34b8) == 0x34b8);
static_assert(offsetof(Rain, field_34bc) == 0x34bc);
static_assert(offsetof(Rain, field_34c0) == 0x34c0);
static_assert(offsetof(Rain, field_3550) == 0x3550);
static_assert(offsetof(Rain, field_3640) == 0x3640);
static_assert(offsetof(Rain, field_3644) == 0x3644);
static_assert(offsetof(Rain, field_3648) == 0x3648);
static_assert(offsetof(Rain, field_364c) == 0x364c);
static_assert(offsetof(Rain, field_3690) == 0x3690);
static_assert(offsetof(Rain, field_3830) == 0x3830);
static_assert(offsetof(Rain, field_3834) == 0x3834);
static_assert(offsetof(Rain, field_3838) == 0x3838);
static_assert(offsetof(Rain, field_3840) == 0x3840);
static_assert(offsetof(Rain, field_3844) == 0x3844);
static_assert(offsetof(Rain, field_3848) == 0x3848);
static_assert(offsetof(Rain, field_3850) == 0x3850);
static_assert(offsetof(Rain, field_3854) == 0x3854);
static_assert(offsetof(Rain, field_3858) == 0x3858);
static_assert(offsetof(Rain, field_3860) == 0x3860);
static_assert(offsetof(Rain, field_3864) == 0x3864);
static_assert(offsetof(Rain, field_3868) == 0x3868);
static_assert(offsetof(Rain, field_3870) == 0x3870);

}  // namespace nfs::world
