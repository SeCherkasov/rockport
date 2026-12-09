#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::attrib {

// CameraAnchor, as its methods read it. Offsets are from the bodies at
// 0x00471370, 0x004713C0; this partial view does not prove an allocation size.
// Fields at 0x0, 0x4, 0x8, 0x10, 0x20, 0x40, 0x50 are from the bodies at
// 0x00468FA0.
// The range prefix is witnessed by 468FA0; this is not an allocation size.
struct CameraRangeState {
    float vector[3];
    unsigned char unk_0c[4];
    float length;
    unsigned char unk_14[0xc];
    float previousPosition[3];
    unsigned char unk_2c[0x14];
    float rotatedRate[4];
    float rotation[16];
};
static_assert(sizeof(CameraRangeState) == 0x90);
static_assert(offsetof(CameraRangeState, length) == 0x10);
static_assert(offsetof(CameraRangeState, previousPosition) == 0x20);
static_assert(offsetof(CameraRangeState, rotatedRate) == 0x40);
static_assert(offsetof(CameraRangeState, rotation) == 0x50);

struct CameraAnchor {
    union {
        CameraRangeState range;
        struct {
            float field_0;
            float field_4;
            float field_8;
            unsigned char pad_c[0x4];
            float field_10;
            unsigned char pad_14[0xc];
            float field_20;
            unsigned char pad_24[0x1c];
            unsigned char field_40;
            unsigned char pad_41[0xf];
            unsigned char field_50;
            unsigned char pad_51[0x3f];
        };
    };
    unsigned field_90;
    unsigned char pad_94[0x30];
    float field_c4;
    unsigned short field_c8;
    unsigned short field_ca;
    float field_cc;
    unsigned field_d0;
    unsigned field_d4;
    unsigned short field_d8;
    unsigned char pad_da[0x2];
    unsigned field_dc;
    unsigned short field_e0;

    void Destroy();
    // The opaque native seat also matches the existing scalar-delete callback.
    static void NFS_THISCALL DestroyEntry(void*) __attribute__((naked, noipa));

    // Four original stack words; elapsed/point remain native formal cells.
    static void NFS_THISCALL UpdateRange(CameraAnchor* self, float elapsed,
        void* frame, const float* point, unsigned unread);

private:
    struct DestructionFrame;
    struct Destruction;
    static void DestroyIncoming(CameraAnchor*, DestructionFrame*)
        __attribute__((noipa, force_align_arg_pointer));
    static void ReleaseAttributes(void*);
    static void ReleaseUnwindCredit(void*);
    static void UnwindAttributes(void*);
    void CaptureRangeFrame(void* frame, float& travelled);
};

static_assert(offsetof(CameraAnchor, field_0) == 0x0);
static_assert(offsetof(CameraAnchor, field_4) == 0x4);
static_assert(offsetof(CameraAnchor, field_8) == 0x8);
static_assert(offsetof(CameraAnchor, field_10) == 0x10);
static_assert(offsetof(CameraAnchor, field_20) == 0x20);
static_assert(offsetof(CameraAnchor, field_40) == 0x40);
static_assert(offsetof(CameraAnchor, field_50) == 0x50);
static_assert(offsetof(CameraAnchor, field_90) == 0x90);
static_assert(offsetof(CameraAnchor, field_c4) == 0xc4);
static_assert(offsetof(CameraAnchor, field_c8) == 0xc8);
static_assert(offsetof(CameraAnchor, field_ca) == 0xca);
static_assert(offsetof(CameraAnchor, field_cc) == 0xcc);
static_assert(offsetof(CameraAnchor, field_d0) == 0xd0);
static_assert(offsetof(CameraAnchor, field_d4) == 0xd4);
static_assert(offsetof(CameraAnchor, field_d8) == 0xd8);
static_assert(offsetof(CameraAnchor, field_dc) == 0xdc);
static_assert(offsetof(CameraAnchor, field_e0) == 0xe0);

}  // namespace nfs::attrib
