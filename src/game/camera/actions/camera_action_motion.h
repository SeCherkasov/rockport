#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::camera {
using CameraActionMotionWord = unsigned __attribute__((may_alias));
// Borrowed event prefix: the native callback reads kind and this vector only.
struct __attribute__((may_alias)) CameraActionMotionEvent {
    unsigned char unknown00[0x1c];
    volatile unsigned kind;
    volatile float vector[3];
};
static_assert(offsetof(CameraActionMotionEvent, kind) == 0x1c);
static_assert(offsetof(CameraActionMotionEvent, vector) == 0x20);

// Prefix measured from the registered pose receiver, not the whole action.
// Table895120 is published by shared interface constructor480FF0 and the
// already owned action lifetimes. No complete allocation size is assumed.
struct __attribute__((may_alias)) CameraActionMotionState {
    unsigned field_0;
    unsigned char unknown04[0x34];
    volatile float kindTwoAmplitude;
    volatile float kindThreeAmplitude;
    volatile float kindOneAmplitude;
    volatile float gain;

    static void NFS_THISCALL Destroy(CameraActionMotionState*);
    static CameraActionMotionState* NFS_THISCALL Delete(CameraActionMotionState*, unsigned flags);
    unsigned Accumulate(const CameraActionMotionEvent* event);
    static unsigned AccumulateIncoming(CameraActionMotionState*,
                                        volatile CameraActionMotionWord*);
    static unsigned NFS_THISCALL AccumulateEntry(CameraActionMotionState*,
                                                 const CameraActionMotionEvent*);
};
static_assert(offsetof(CameraActionMotionState, field_0) == 0);
static_assert(offsetof(CameraActionMotionState, unknown04) == 4);
static_assert(offsetof(CameraActionMotionState, kindTwoAmplitude) == 0x38);
static_assert(offsetof(CameraActionMotionState, kindThreeAmplitude) == 0x3c);
static_assert(offsetof(CameraActionMotionState, kindOneAmplitude) == 0x40);
static_assert(offsetof(CameraActionMotionState, gain) == 0x44);
}  // namespace nfs::camera
