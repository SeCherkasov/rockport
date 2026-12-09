#pragma once

#include <cstddef>
#include <cstdint>
#include "game/math/calculation.h"
#if defined(__i386__)
#define NFS_ROAD_LANE_ENTRY __attribute__((naked, noipa))
#else
#define NFS_ROAD_LANE_ENTRY
#endif
#include "core/original.h"

namespace nfs::world {

// Road-profile header; slot words follow at +4. Not a navigator or cookie.
struct __attribute__((may_alias)) RoadLaneProfile {
    unsigned char count;
    unsigned char middle;
    unsigned char unk_02[2];

    // Bits18..31 of the lane word, preserving signed extraction and raw read.
    int PackedUpper(unsigned lane) const {
        using Word = unsigned __attribute__((may_alias));
        const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(this) + 4u + lane * 4u;
        const unsigned word = *reinterpret_cast<const volatile Word*>(address);
        return __builtin_bit_cast(int, word) >> 18;
    }

    static int NFS_THISCALL LaneSpan(const RoadLaneProfile* profile,
        unsigned char first, unsigned char second);
    static int NFS_THISCALL TrafficLaneCount(const RoadLaneProfile* profile,
        unsigned char upward);
    static int NFS_THISCALL DirectionalTrafficLaneCount(const RoadLaneProfile* profile,
        unsigned char first, unsigned char second);
    static int NFS_THISCALL DirectionalTrafficLane(const RoadLaneProfile* profile,
        int which, unsigned char first, unsigned char second);
    static int NFS_THISCALL ReverseTrafficLane(const RoadLaneProfile* profile,
        int which, unsigned upwardWord) NFS_ROAD_LANE_ENTRY;
    static math::Calculation NFS_THISCALL LaneOffset(const RoadLaneProfile* profile,
        unsigned index, unsigned char mirrored);

    int NthTrafficLane(int which, unsigned char upward) const;
    int NthTrafficLane(int which, unsigned char first, unsigned char second) const;

private:
    using ArgumentWord = unsigned __attribute__((may_alias));
    struct ReverseLaneSelection;
    static int SelectReverseTrafficLane(const RoadLaneProfile*,
        const volatile ArgumentWord*, ReverseLaneSelection*)
        __attribute__((noipa, force_align_arg_pointer));
    static long double NFS_THISCALL OffsetIncoming(const RoadLaneProfile*,
        volatile ArgumentWord* words);
};
static_assert(sizeof(RoadLaneProfile) == 0x04);
static_assert(offsetof(RoadLaneProfile, middle) == 0x01);

}  // namespace nfs::world

#undef NFS_ROAD_LANE_ENTRY
