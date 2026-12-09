#if defined(__x86_64__)
#include "game/world/roads/road_lane_profile.h"
#include "game/world/roads/road_lane_offset_scale.h"
#include "game/math/calculation.h"
#include <bit>

namespace nfs::world {
// 8EB33C is the mutable scale consumed by LaneOffset. Native storage owns
// the same two scalar words without an address-width dependency.
RoadLaneOffsetScaleRecord roadLaneOffsetScale{std::bit_cast<float>(0x3c480640u), 0x42a3d1ecu};
namespace {
unsigned SlotWord(const RoadLaneProfile* profile, unsigned index) {
    using Word = unsigned __attribute__((may_alias));
    return *reinterpret_cast<const volatile Word*>(
        reinterpret_cast<const unsigned char*>(profile) + 4 + index * 4);
}
}
int RoadLaneProfile::NthTrafficLane(int which, unsigned char upward) const {
    const int total = count, centre = middle;
    const int span = upward ? total - centre : centre;
    int answer = upward ? centre : total - centre;
    int seen = 0;
    for (int step = 0; step < span; ++step) {
        const int index = upward ? centre + step : centre - step - 1;
        if ((SlotWord(this, index) & 15u) == 1u) {
            if (seen++ == which) return index;
            answer = index;
        }
    }
    return answer;
}
int RoadLaneProfile::NthTrafficLane(int which, unsigned char first,
    unsigned char second) const {
    return NthTrafficLane(which, static_cast<unsigned char>(first ^ second));
}
int RoadLaneProfile::ReverseTrafficLane(const RoadLaneProfile* profile,
    int which, unsigned upwardWord) {
    const volatile RoadLaneProfile& observed = *profile;
    const bool upward = static_cast<unsigned char>(upwardWord) != 0;
    const int total = observed.count, centre = observed.middle;
    const int span = upward ? total - centre : centre;
    int answer = upward ? centre : total - centre;
    int seen = 0;
    for (int step = span - 1; step >= 0; --step) {
        const int index = upward ? centre + step : centre - step - 1;
        if ((SlotWord(profile, index) & 15u) == 1u) {
            answer = index;
            if (seen++ == which) return answer;
        }
    }
    return answer;
}
int RoadLaneProfile::LaneSpan(const RoadLaneProfile* profile,
    unsigned char first, unsigned char second) {
    const volatile RoadLaneProfile& observed = *profile;
    const int centre = observed.middle;
    return first == second ? centre : static_cast<int>(observed.count) - centre;
}
int RoadLaneProfile::TrafficLaneCount(const RoadLaneProfile* profile,
    unsigned char upward) {
    const volatile RoadLaneProfile& observed = *profile;
    const int centre = observed.middle;
    const int span = upward ? static_cast<int>(observed.count) - centre : centre;
    int found = 0;
    for (int step = 0; step < span; ++step) {
        const unsigned index = upward ? static_cast<unsigned>(step)
            : static_cast<unsigned>(observed.count) - static_cast<unsigned>(step) - 1u;
        if ((SlotWord(profile, index) & 15u) == 1u) ++found;
    }
    return found;
}
int RoadLaneProfile::DirectionalTrafficLaneCount(const RoadLaneProfile* profile,
    unsigned char first, unsigned char second) {
    return TrafficLaneCount(profile, static_cast<unsigned char>(first ^ second));
}
int RoadLaneProfile::DirectionalTrafficLane(const RoadLaneProfile* profile,
    int which, unsigned char first, unsigned char second) {
    return ReverseTrafficLane(profile, which, static_cast<unsigned char>(first ^ second));
}
math::Calculation RoadLaneProfile::LaneOffset(const RoadLaneProfile* profile,
    unsigned index, unsigned char mirrored) {
    if (mirrored) index = static_cast<const volatile RoadLaneProfile*>(profile)->count - index - 1u;
    const int packed = profile->PackedUpper(index);
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return Real(packed) * roadLaneOffsetScale.packedOffsetScale;
    });
}
}
#else
#include "game/world/roads/road_lane_offset_scale.h"
#include "game/world/roads/road_lane_profile.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {
unsigned SlotWord(const RoadLaneProfile* profile, int index) {
    return *reinterpret_cast<const unsigned*>(reinterpret_cast<const unsigned char*>(profile) + 4 + index * 4);
}

// One step of the walk, with the clamp that keeps it inside the array.
int SlotAt(const RoadLaneProfile* profile, unsigned char upward, int up, int down) {
    if (upward != 0) {
        const int total = profile->count;
        return up < total ? up : total - 1;
    }
    return down >= 0 ? down : 0;
}

}  // namespace

// The n-th slot of kind one, walking from the middle outward. The record comes
// in ecx here and the direction is told rather than worked out. With fewer
// than n matches the answer is the last match seen, and with none at all it is
// where the walk started -- which is not the same value for the two
// directions, and is why it is set before the span is even known.
int RoadLaneProfile::NthTrafficLane(int which, unsigned char upward) const {
    const int middle = this->middle;
    const int total = count;

    int span;
    int answer;
    if (upward != 0) {
        span = total - middle;
        answer = middle;
    } else {
        span = middle;
        answer = total - middle;
    }
    if (span <= 0) {
        return answer;
    }

    int seen = 0;
    int up = middle;
    int down = middle - 1;
    for (int taken = 0; taken < span; ++taken) {
        const int index = SlotAt(this, upward, up, down);
        if ((SlotWord(this, index) & 0xfu) == 1u) {
            const int before = seen;
            ++seen;
            if (which == before) {
                return index;
            }
            answer = index;
        }
        ++up;
        --down;
    }
    return answer;
}

int RoadLaneProfile::NthTrafficLane(int which, unsigned char first, unsigned char second) const {
    const unsigned char upward = static_cast<unsigned char>(first ^ second);
    return NthTrafficLane(which, upward);
}

}  // namespace nfs::world

namespace nfs::world {
// Reverse selection retains the three published native frame words.
struct RoadLaneProfile::ReverseLaneSelection {
    ArgumentWord answer;
    ArgumentWord seen;
    ArgumentWord profile;
};

int RoadLaneProfile::SelectReverseTrafficLane(const RoadLaneProfile* profile,
    const volatile ArgumentWord* words, ReverseLaneSelection* storage) {
    static_assert(sizeof(ReverseLaneSelection) == 12);
    static_assert(offsetof(ReverseLaneSelection, answer) == 0);
    static_assert(offsetof(ReverseLaneSelection, seen) == 4);
    static_assert(offsetof(ReverseLaneSelection, profile) == 8);
    volatile ReverseLaneSelection& frame = *storage;
    const bool upward = static_cast<unsigned char>(words[1]) != 0;
    const int total = static_cast<const volatile RoadLaneProfile*>(profile)->count;
    const int middle = static_cast<const volatile RoadLaneProfile*>(profile)->middle;
    frame.profile = reinterpret_cast<unsigned>(profile);
    frame.seen = 0;
    const int span = upward ? total - middle : middle;
    int answer = upward ? middle : total - middle;
    frame.answer = static_cast<unsigned>(answer);
    int step = span - 1;
    if (step < 0) return answer;

    int low = middle - step - 1;
    unsigned current = reinterpret_cast<unsigned>(profile);
    do {
        int index;
        if (static_cast<unsigned char>(words[1]) != 0) {
            const int raised = middle + step;
            index = raised < total ? raised : total - 1;
        } else {
            index = low >= 0 ? low : 0;
        }
        const unsigned address = current + 4u + static_cast<unsigned>(index) * 4u;
        const unsigned slot = *reinterpret_cast<const volatile ArgumentWord*>(address);
        if ((slot & 0xfu) == 1u) {
            const unsigned before = frame.seen;
            frame.seen = before + 1u;
            const unsigned wanted = words[0];
            answer = index;
            if (wanted == before) return answer;
            current = frame.profile;
            frame.answer = static_cast<unsigned>(answer);
        } else {
            answer = __builtin_bit_cast(int, frame.answer);
        }
        --step;
        ++low;
    } while (step >= 0);
    return answer;
}

int NFS_THISCALL RoadLaneProfile::ReverseTrafficLane(
    const RoadLaneProfile*, int, unsigned) {
    asm volatile(
        "subl $12, %%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "movl %%esp, %%eax\n\t"
        "leal 16(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "leal 24(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -24\n\t"
        "ret $8\n\t"
        : : [body] "i"(&SelectReverseTrafficLane));
}

int NFS_THISCALL RoadLaneProfile::LaneSpan(const RoadLaneProfile* profile,
    unsigned char first, unsigned char second) {
    const volatile RoadLaneProfile& observed = *profile;
    const int middle = observed.middle;
    if (first == second) return middle;
    return static_cast<int>(observed.count) - middle;
}

int NFS_THISCALL RoadLaneProfile::TrafficLaneCount(const RoadLaneProfile* profile,
    unsigned char upward) {
    const volatile RoadLaneProfile& observed = *profile;
    const int middle = observed.middle;
    const int span = upward != 0 ? static_cast<int>(observed.count) - middle : middle;
    int found = 0;
    for (int step = 0; step < span; ++step) {
        // The reverse walk reads the published total on each step.
        const unsigned index = upward != 0 ? static_cast<unsigned>(step)
            : static_cast<unsigned>(observed.count) - static_cast<unsigned>(step) - 1u;
        using Word = unsigned __attribute__((may_alias));
        const unsigned address = reinterpret_cast<unsigned>(profile) + 4u + index * 4u;
        const unsigned lane = *reinterpret_cast<const volatile Word*>(address);
        if ((lane & 0xfu) == 1u) ++found;
    }
    return found;
}

int NFS_THISCALL RoadLaneProfile::DirectionalTrafficLaneCount(
    const RoadLaneProfile* profile, unsigned char first, unsigned char second) {
    return TrafficLaneCount(profile, static_cast<unsigned char>(first ^ second));
}

int NFS_THISCALL RoadLaneProfile::DirectionalTrafficLane(
    const RoadLaneProfile* profile, int which, unsigned char first, unsigned char second) {
    return ReverseTrafficLane(profile, which,
        static_cast<unsigned char>(first ^ second));
}

__attribute__((noipa)) long double NFS_THISCALL RoadLaneProfile::OffsetIncoming(
    const RoadLaneProfile* profile, volatile ArgumentWord* words) {
    const bool mirrored = static_cast<unsigned char>(words[1]) != 0;
    unsigned index;
    if (mirrored) {
        const unsigned total = static_cast<const volatile RoadLaneProfile*>(profile)->count;
        index = total - words[0] - 1u;
    } else {
        index = words[0];
    }
    const int packed = profile->PackedUpper(index);
    // Native41068D publishes into the true second formal, not a private copy.
    words[1] = __builtin_bit_cast(unsigned, packed);
    long double reply;
    asm volatile("fildl %[integer]\n\tfmuls %[scale]"
        : "=t"(reply)
        : [integer] "m"(words[1]),
          [scale] "m"(*reinterpret_cast<const volatile float*>(RoadLaneOffsetScaleAddress()))
        : "memory");
    return reply;
}

__attribute__((naked)) long double NFS_THISCALL RoadLaneProfile::LaneOffset(
    const RoadLaneProfile*, unsigned, unsigned char) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $8"
        : : [body] "i"(&OffsetIncoming));
}
} // namespace nfs::world

NFS_BIND_CODE(0x004042a0, nfs::world::RoadLaneProfile::LaneSpan);
NFS_DIAGNOSTIC_CODE(0x004042a0, nfs::world::RoadLaneProfile::LaneSpan);
NFS_BIND_CODE(0x00410670, nfs::world::RoadLaneProfile::LaneOffset);
NFS_DIAGNOSTIC_CODE(0x00410670, nfs::world::RoadLaneProfile::LaneOffset);
NFS_BIND_CODE(0x0076e890, nfs::world::RoadLaneProfile::TrafficLaneCount);
NFS_DIAGNOSTIC_CODE(0x0076e890, nfs::world::RoadLaneProfile::TrafficLaneCount);
NFS_BIND_CODE(0x0076e980, nfs::world::RoadLaneProfile::ReverseTrafficLane);
NFS_DIAGNOSTIC_CODE(0x0076e980, nfs::world::RoadLaneProfile::ReverseTrafficLane);
NFS_BIND_CODE(0x00773a60, nfs::world::RoadLaneProfile::DirectionalTrafficLaneCount);
NFS_DIAGNOSTIC_CODE(0x00773a60, nfs::world::RoadLaneProfile::DirectionalTrafficLaneCount);
NFS_BIND_CODE(0x00773aa0, nfs::world::RoadLaneProfile::DirectionalTrafficLane);
NFS_DIAGNOSTIC_CODE(0x00773aa0, nfs::world::RoadLaneProfile::DirectionalTrafficLane);

#endif
