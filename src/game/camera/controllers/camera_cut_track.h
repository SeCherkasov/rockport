#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>

namespace nfs::camera {
struct __attribute__((may_alias)) CameraCutClock {
    unsigned unknown00;
    volatile unsigned kind;
};
struct __attribute__((may_alias)) CameraCutRecord {
    unsigned char unknown00[0x10];
    volatile float key;
    unsigned char unknown14[0x70];
};
struct __attribute__((may_alias)) CameraSpanOutputs {
    float* volatile key;
    float* volatile next;
    float* volatile place;
};

// The prefix precedes inline 0x84-byte cut records; it is not the full extent.
struct __attribute__((may_alias)) CameraCutTrack {
#if defined(__x86_64__)
    CameraCutTrack* volatile next;
    CameraCutTrack* volatile previous;
#else
    unsigned char unknown00[8];
#endif
    CameraCutClock* volatile clock;
    volatile float start;
    volatile float duration;
    volatile short count;
    unsigned char unknown16[0x12];

    math::Calculation Progress() const;
    int FindSegment(const volatile float& value) const;
    __attribute__((noipa)) static int FindSegmentArguments(
        const CameraCutTrack*, const volatile float&);
    CameraCutRecord* SampleSpan(const volatile CameraSpanOutputs& actualOutputs);
    CameraCutRecord* RecordAt(int index) const;
    void PublishKey(int index, float* output) const;
    __attribute__((noipa)) static CameraCutRecord* SampleArguments(
        CameraCutTrack*, const volatile CameraSpanOutputs&);
};
static_assert(sizeof(CameraCutRecord) == 0x84);
static_assert(offsetof(CameraCutRecord, key) == 0x10);
#if defined(__i386__)
static_assert(sizeof(CameraCutTrack) == 0x28);
static_assert(offsetof(CameraCutTrack, count) == 0x14);
static_assert(sizeof(CameraSpanOutputs) == 12);
#endif

#if defined(__i386__)
__attribute__((naked, noipa))
#endif
int NFS_THISCALL LastEntryAtOrBelow_46d2e0(void*, float);
void* NFS_THISCALL FindSpanAt_47b150(void*, float*, float*, float*);
} // namespace nfs::camera

namespace nfs::world { math::Calculation NFS_THISCALL Progress_47b030(void*); }
