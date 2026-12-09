#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::camera {

// Borrowed camera storage, distinct from the 0x70-byte rendering SceneView.
// Static and embedded arrays establish the 0x2c0 record stride. Undescribed
// bytes remain opaque; Initialize does not clear the entire record.
struct __attribute__((may_alias)) CameraFrame {
    unsigned char unknown00[0x70];
    volatile unsigned parameters70[4];
    volatile unsigned parameters80[4];
    volatile unsigned parameters90[4];
    volatile unsigned parametersA0[4];
    volatile float focusDistance;
    volatile unsigned unknownB4;
    volatile unsigned unknownB8;
    volatile float projectionBC;
    volatile float projectionC0;
    volatile unsigned short projectionAngle;
    unsigned char unknownC6[2];
    volatile unsigned unknownC8;
    volatile float projectionCC;
    unsigned char unknownD0[0x1d0];
    volatile unsigned char resetHistory;
    unsigned char unknown2A1[3];
    volatile float step;
    volatile unsigned unknown2A8;
    volatile unsigned unknown2AC;
    volatile unsigned unknown2B0;
    unsigned char unknown2B4[0xc];

    static CameraFrame* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer)) Initialize(CameraFrame* self);

private:
    void ResetHistoryParameters();
    void ResetProjectionParameters();
    void ResetFrameParameters();
};

static_assert(offsetof(CameraFrame, parameters70) == 0x70);
static_assert(offsetof(CameraFrame, parameters80) == 0x80);
static_assert(offsetof(CameraFrame, parameters90) == 0x90);
static_assert(offsetof(CameraFrame, parametersA0) == 0xa0);
static_assert(offsetof(CameraFrame, focusDistance) == 0xb0);
static_assert(offsetof(CameraFrame, unknownB4) == 0xb4);
static_assert(offsetof(CameraFrame, unknownB8) == 0xb8);
static_assert(offsetof(CameraFrame, projectionBC) == 0xbc);
static_assert(offsetof(CameraFrame, projectionC0) == 0xc0);
static_assert(offsetof(CameraFrame, projectionAngle) == 0xc4);
static_assert(offsetof(CameraFrame, unknownC8) == 0xc8);
static_assert(offsetof(CameraFrame, projectionCC) == 0xcc);
static_assert(offsetof(CameraFrame, resetHistory) == 0x2a0);
static_assert(offsetof(CameraFrame, step) == 0x2a4);
static_assert(offsetof(CameraFrame, unknown2A8) == 0x2a8);
static_assert(offsetof(CameraFrame, unknown2AC) == 0x2ac);
static_assert(offsetof(CameraFrame, unknown2B0) == 0x2b0);
static_assert(sizeof(CameraFrame) == 0x2c0);

}  // namespace nfs::camera
