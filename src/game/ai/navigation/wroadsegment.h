#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world { struct RoadLaneProfile; }

namespace nfs::ai {

// Packed 22-byte RN segment, loaded from the network bundle.
struct __attribute__((may_alias)) WRoadSegment {
    // Native replies retain the raw Z component in EAX, ECX=0, EDX=out.
    static unsigned NFS_THISCALL DirectionForNonzeroEnd(const WRoadSegment*, float*)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL DirectionForZeroEnd(const WRoadSegment*, float*)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL Direction(const WRoadSegment*, unsigned end,
        float*) __attribute__((naked, noipa));
    static float* NFS_THISCALL ForwardVector(const WRoadSegment*, unsigned end,
        float*) __attribute__((naked, noipa));
    static float* NFS_STDCALL DirectionPair(const WRoadSegment*, float* second,
        float* first) __attribute__((naked, noipa));
    static float* NFS_STDCALL DirectionPairByIndex(unsigned, float*, float*)
        __attribute__((naked, noipa));
    static float* NFS_STDCALL ForwardDirection(const WRoadSegment*, float*)
        __attribute__((naked, noipa));
    static void NFS_THISCALL StartControl(const WRoadSegment*, float*)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL IsProfileReversed(const WRoadSegment*, unsigned end)
        __attribute__((naked, noipa));
    static world::RoadLaneProfile* NFS_STDCALL ProfileForEnd(
        const WRoadSegment*, unsigned end) __attribute__((naked, noipa));
    static long double NFS_STDCALL MeasureEndOffsetByIndex(int segment, int end)
        __attribute__((naked, noipa));
    unsigned short nodeIndices[2];
    unsigned short packedLength;
    unsigned char unk_06[4];
    union {
        unsigned short flags;
        struct { unsigned char routeFlags, raceFlags; };
    };
    unsigned short field_c;
    unsigned short field_e;
    signed char field_10;
    signed char field_11;
    signed char field_12;
    signed char field_13;
    signed char field_14;
    signed char field_15;

private:
    struct EndOffset;
    static long double MeasureEndOffset(const volatile unsigned* arguments, EndOffset*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned UnpackDirection(const WRoadSegment*, unsigned end, float*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned long long UnpackForward(const WRoadSegment*, unsigned,
        volatile unsigned*) __attribute__((noipa, force_align_arg_pointer));
    static unsigned long long UnpackPair(volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NodeDelta(const WRoadSegment*, float*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned long long UnpackStartControl(const WRoadSegment*,
        const volatile unsigned*, unsigned* output)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned long long LookupProfile(const WRoadSegment*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
};

static_assert(offsetof(WRoadSegment, nodeIndices) == 0);
static_assert(offsetof(WRoadSegment, packedLength) == 4);
static_assert(offsetof(WRoadSegment, flags) == 0xa);
static_assert(offsetof(WRoadSegment, routeFlags) == 0xa);
static_assert(offsetof(WRoadSegment, field_c) == 0xc);
static_assert(offsetof(WRoadSegment, field_e) == 0xe);
static_assert(offsetof(WRoadSegment, field_10) == 0x10);
static_assert(offsetof(WRoadSegment, field_11) == 0x11);
static_assert(offsetof(WRoadSegment, field_12) == 0x12);
static_assert(offsetof(WRoadSegment, field_13) == 0x13);
static_assert(offsetof(WRoadSegment, field_14) == 0x14);
static_assert(offsetof(WRoadSegment, field_15) == 0x15);
static_assert(sizeof(WRoadSegment) == 0x16);

}  // namespace nfs::ai
