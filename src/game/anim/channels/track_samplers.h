#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::anim {
// Internal call packet, not an object/file overlay. It also records the
// physical EAX=index+1 seed required by the existing channel accumulator.
struct TrackInterpolationPacket {
    unsigned shape, width, index, values, output, slots, factor;
};
static_assert(sizeof(TrackInterpolationPacket) == 28);
static_assert(offsetof(TrackInterpolationPacket, width) == 4);
static_assert(offsetof(TrackInterpolationPacket, index) == 8);
static_assert(offsetof(TrackInterpolationPacket, values) == 12);
static_assert(offsetof(TrackInterpolationPacket, output) == 16);
static_assert(offsetof(TrackInterpolationPacket, slots) == 20);
static_assert(offsetof(TrackInterpolationPacket, factor) == 24);

struct PinnedInterpolationPacket {
    unsigned decoder, index, values, output, slots, factor, groups, selection;
};
static_assert(sizeof(PinnedInterpolationPacket) == 32);
static_assert(offsetof(PinnedInterpolationPacket, index) == 4);
static_assert(offsetof(PinnedInterpolationPacket, values) == 8);
static_assert(offsetof(PinnedInterpolationPacket, output) == 12);
static_assert(offsetof(PinnedInterpolationPacket, slots) == 16);
static_assert(offsetof(PinnedInterpolationPacket, factor) == 20);
static_assert(offsetof(PinnedInterpolationPacket, groups) == 24);
static_assert(offsetof(PinnedInterpolationPacket, selection) == 28);

// Distinct existing8960E8/896138 prefixes. The fields describe witnessed
// track/cache publications, not a common allocation or a new file format.
struct ScalarTrackSampler {
    unsigned char unknown00[0x0c];
    void* track;
    int cachedKey;
    void* values;
    int selectedCount;
    unsigned short* selection;
    void* pinnedSelection;

    static unsigned NFS_THISCALL Sample(void* self, float time, void* output,
                                        void* pinned);
    static unsigned Prepare(unsigned self, const volatile unsigned* time);
    // Actual F=S-1Ch. Returns physical pre-AL EAX to the raw POP/AL tail.
    static unsigned Run(unsigned frame, unsigned self, unsigned capturedTime);
    static unsigned Interpolate(const TrackInterpolationPacket* packet);

    static unsigned NFS_THISCALL SamplePinned(void* self, float time, void* output,
                                              void* selector);
    static unsigned RunPinned(unsigned frame, unsigned self, unsigned selector,
                                unsigned changed);
    static unsigned InterpolatePinned(const PinnedInterpolationPacket* packet);
};
struct FourWordTrackSampler {
    unsigned char unknown00[0x0c];
    void* track;
    int cachedKey;
    void* values;
    int selectedCount;
    unsigned short* selection;
    void* pinnedSelection;

    static unsigned NFS_THISCALL Sample(void* self, float time, void* output,
                                        void* pinned);
    static void Prepare(unsigned self);
    // Actual F=S-30h. Endpoint packet remains at actual F20..F2F.
    static unsigned Run(unsigned frame, unsigned self);

    static unsigned NFS_THISCALL SamplePinned(void* self, float time, void* output,
                                              void* selector);
    static unsigned RunPinned(unsigned frame, unsigned self, unsigned selector,
                                unsigned changed);
};
static_assert(offsetof(ScalarTrackSampler, track) == 0x0c);
static_assert(offsetof(ScalarTrackSampler, cachedKey) == 0x10);
static_assert(offsetof(ScalarTrackSampler, values) == 0x14);
static_assert(offsetof(ScalarTrackSampler, selectedCount) == 0x18);
static_assert(offsetof(ScalarTrackSampler, selection) == 0x1c);
static_assert(offsetof(ScalarTrackSampler, pinnedSelection) == 0x20);
static_assert(offsetof(FourWordTrackSampler, track) == 0x0c);
static_assert(offsetof(FourWordTrackSampler, cachedKey) == 0x10);
static_assert(offsetof(FourWordTrackSampler, values) == 0x14);
static_assert(offsetof(FourWordTrackSampler, selectedCount) == 0x18);
static_assert(offsetof(FourWordTrackSampler, selection) == 0x1c);
static_assert(offsetof(FourWordTrackSampler, pinnedSelection) == 0x20);
}  // namespace nfs::anim
