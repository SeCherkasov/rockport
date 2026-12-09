#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/world/roads/roadspline.h"
#include "game/attrib/instances/attrib.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/path_finder_publication.h"
#include "game/ai/navigation/wroadsegment.h"
#include "game/world/roads/road_lane_profile.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
float LargerThenCapped(float left, float right, float cap);
using LargerThenCappedFn = float(float left, float right, float cap);
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
int PointInsideGrownRange(const float* low, const float* high, const float* point, float margin);
}  // namespace nfs::math
namespace nfs::world {
long double Normalize_762300(float* vector);
void* NFS_THISCALL PathFinder_Pending(void* self, const void* owner);
}  // namespace nfs::world

// WRoadNav, zWorld2.obj.


namespace nfs::world { namespace {
using RawWord = unsigned __attribute__((may_alias));
unsigned ReadWord(const volatile float& value) {
    return *reinterpret_cast<const volatile RawWord*>(&value);
}
void WriteWord(float& destination, unsigned word) {
    *reinterpret_cast<volatile RawWord*>(&destination) = word;
}
} }

namespace nfs::world {
unsigned NFS_THISCALL WRoadNav::SetPathPolicy(WRoadNav* self, unsigned policy) {
    *reinterpret_cast<volatile unsigned*>(&self->field_7c) = policy;
    return policy;
}

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00404570. The flag at +0x51, raised only when the caller and the global
// both agree, and answered as well as stored.
int WRoadNav::SetRaceFilter(unsigned char asked) {
    const int agreed =
        (asked != 0 && NFS_OBJ(bss_009B3829, .field_00) != 0) ? 1 : 0;
    this->field_51 = static_cast<unsigned char>(agreed);
    return agreed;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x004046B0. Armed, and either of the two pointers set.
int WRoadNav::IsOccluded() {
    if (this->trailEnabled == 0) return 0;
    if (this->occlusion[0] != nullptr) return 1;
    return this->occlusion[1] != nullptr ? 1 : 0;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00765FD0. Whether the thing is to be drawn the other way about: three
// flags have to stand, the record has to carry the top bit, and then its bit
// two has to disagree with the byte at +0x8C. Twenty-two bytes to the record.
bool WRoadNav::IsWrongWay() const {
    if (this->field_51 == 0u) {
        return false;
    }
    if (NFS_OBJ(bss_009B3829, .field_00) == 0u) {
        return false;
    }
    if (this->field_50 == 0u) {
        return false;
    }
    const int index = this->segmentIndex;
    const char* const table = reinterpret_cast<const char*>(::nfs::world::PublishedRoadNetwork().segments);
    const unsigned bits = At<unsigned short>(table + index * 0x16, 0xa);
    if ((bits >> 15) == 0u) {
        return false;
    }
    const unsigned wanted = this->segmentEnd == 1u ? 1u : 0u;
    return ((bits >> 2) & 0x1u) != wanted;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00766640. Whether the run of half-words at +0x2E4 holds the code, and only
// while the object stands at the third state. Both bounds are signed.
bool WRoadNav::IsSegmentInPath(unsigned code) const {
    if (this->navigationMode != 3) {
        return false;
    }
    const int count = this->field_2e0;
    if (count <= 0) {
        return false;
    }
    const unsigned short* cursor = this->pathSegments;
    for (int index = 0; index < count; ++index) {
        if (code == *cursor) {
            return true;
        }
        ++cursor;
    }
    return false;
}

}  // namespace nfs::world

namespace nfs::world {
namespace {

}  // namespace


}  // namespace nfs::world

namespace nfs::world {
// 0x00770090, 30 bytes. One when the path finder at 0x009B38FC exists and
// its Pending (0x0076D380, thiscall, `ret 0x4`) answers non-null for this
// navigator, which the original pushes straight from ecx. The caller
// 0x0042F454 tests al. thiscall with no stack words, `ret`.
using Finding770090PendingFn = void* NFS_THISCALL(void* self,
                                                  const void* owner);

unsigned WRoadNav::IsFinding() {
    auto* const finder = kPublishedPathFinder.Ref();
    if (finder == nullptr) {
        return 0u;
    }
    if (::nfs::Named<Finding770090PendingFn>(&::nfs::world::PathFinder_Pending)(finder, this) ==
        nullptr) {
        return 0u;
    }
    return 1u;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00774230, 38 bytes. WRoadNav::ResetCookieTrail: empties the trail at
// +0x8 when there is one (count +0x0 to 0, last +0x4 to -1), clears +0x4
// and refills it (WRoadNav::UpdateCookieTrail 0x0076EC70, thiscall on
// this, `ret 0x4`) with a threshold of 3.0. thiscall, bare `ret`.

void WRoadNav::ResetCookieTrail() {
    ClearCookieTrail();
    UpdateCookieTrail(0x40400000u);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x007749A0, 30 bytes. 0x0076E340 (thiscall, `ret 0xc`, answer in st(0)
// that is wide on some of its paths) gets the argument, the signed
// halfword at +0x8E and the byte at +0x8C, and its answer is handed back
// untouched. thiscall, `ret 0x4`.

long double WRoadNav::Snap(unsigned bits) {
    return SnapForSegment(bits,
        static_cast<int>(segmentIndex), static_cast<int>(segmentEnd));
}

}  // namespace nfs::world

// zWorld2.obj: a road navigator initialised from another.

namespace nfs::world {
namespace {
long double Wide(float value) {
    return value;
}

}  // namespace

// 0x00777660, 272 bytes. WRoadNav::InitFromOtherNav. Nothing for itself.
// Copies the segment +0x8E, side +0x8C, parameter +0x90, the lane byte
// +0x2C1 (also into +0x2C3), the lane offset +0x2C4 (into +0x2C4, +0x2C8
// and +0x2CC) and the byte +0x50; `reverse` (second stack word) flips the
// side and turns the parameter into 1 - it. On the segment ([0x009B38C0],
// 0x16 bytes each) both bounds are set to the offset (0x0076F4A0 with 0 and
// 1), both controls (0x0076F140 with 1 and 0), the splines rebuilt
// (0x00765C30) and evaluated (0x007753E0); the cookie trail +8 is emptied
// (0, -1), +4 cleared and the trail updated with 3 (0x0076EC70).
// Thiscall, `ret 0x8`.

void WRoadNav::InitializeFromOther(WRoadNav* other, unsigned char reverse) {
    if (other == this) {
        return;
    }
    this->segmentIndex = other->segmentIndex;
    this->segmentEnd = other->segmentEnd;
    WriteWord(this->segmentProgress, ReadWord(other->segmentProgress));
    const unsigned char lane = static_cast<unsigned char>(other->field_2c1);
    reinterpret_cast<unsigned char&>(this->field_2c3) = lane;
    reinterpret_cast<unsigned char&>(this->field_2c1) = lane;
    const unsigned offsetWord = ReadWord(other->laneOffset);
    WriteWord(this->laneOffset, offsetWord);
    WriteWord(this->laneTarget, offsetWord);
    WriteWord(this->laneStart, offsetWord);
    this->field_50 = other->field_50;
    if (reverse != 0) {
        this->segmentEnd ^= 1;
        this->segmentProgress =
            Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - this->segmentProgress;
    }
    void* const segment =
        reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + this->segmentIndex * 0x16;
    SetBoundPos(segment, offsetWord, 0);
    SetBoundPos(segment, offsetWord, 1);
    SetControlPos(segment, 1);
    SetControlPos(segment, 0);
    RebuildSplines(segment);
    EvaluateSplines(segment);
    ClearCookieTrail();
    UpdateCookieTrail(0x40400000u);
}

}  // namespace nfs::world

// zWorld2.obj: a road navigator's lane change.

namespace nfs::world {
// 0x00778250, 259 bytes. WRoadNav::ChangeLanes. With a time (second stack
// word) above zero the change is gradual: the from offsets +0x2C4 and
// +0x2C8 take the current target +0x2CC, the target becomes the offset
// (first word), +0x2D0 the time and +0x2D4 zero. Otherwise, unless +0x2C4
// already equals the offset, all three offsets take it at once, +0x2D0 is
// cleared and the segment +0x8E of [0x009B38C0] (0x16 bytes each) is set:
// on a one-way segment (bit 0 of +0xA) outside mode 6 (+0x80) only the
// start bound and control (0x0076F4A0, 0x0076F140 with 0), otherwise both
// ends; the splines are then rebuilt (0x00765C30) and evaluated
// (0x007753E0). Thiscall, `ret 0x8`.

void WRoadNav::ChangeLanes(unsigned offsetWord, unsigned timeWord) {
    const float offset = __builtin_bit_cast(float, offsetWord);
    const float time = __builtin_bit_cast(float, timeWord);
    if (time > NFS_OBJ(sharedFloatZero)) {
        const unsigned target = ReadWord(this->laneTarget);
        WriteWord(this->laneOffset, target);
        WriteWord(this->laneStart, target);
        WriteWord(this->laneTarget, offsetWord);
        WriteWord(this->laneChangeDuration, timeWord);
        WriteWord(this->laneChangeElapsed, 0u);
        return;
    }
    if (offset == this->laneOffset) {
        return;
    }
    WriteWord(this->laneOffset, offsetWord);
    WriteWord(this->laneTarget, offsetWord);
    WriteWord(this->laneStart, offsetWord);
    WriteWord(this->laneChangeDuration, 0u);
    unsigned char* const segment =
        reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + this->segmentIndex * 0x16;
    if ((segment[0xa] & 0x1) != 0 && this->laneType != 6) {
        SetBoundPos(segment, offsetWord, 0);
        SetControlPos(segment, 0);
    } else {
        SetBoundPos(segment, offsetWord, 0);
        SetBoundPos(segment, offsetWord, 1);
        SetControlPos(segment, 1);
        SetControlPos(segment, 0);
    }
    RebuildSplines(segment);
    EvaluateSplines(segment);
}

}  // namespace nfs::world

// zWorld2.obj: whether traffic may spawn at a road navigator's place.

namespace nfs::world {
// 0x00778820, 240 bytes. WRoadNav::CanTrafficSpawn. Needs a valid
// navigator (+0x50). The segment +0x8E of [0x009B38C0] (0x16 bytes each)
// must have neither bit 0 nor bit 1 of its flags +0xA, and with bit 6 the
// side +0x8C must be non-zero. The segment's end flag for the side
// (0x007647B0) xor (side == 1) picks the profile's (0x00765410)
// traffic lanes (0x0076E890); with none the answer is 0.
// A random one of them (0x0045DA30) is mapped to a lane (0x00773A80 with
// (side == 1) and the end flag), whose offset (word +4 of the profile's
// entry, shifted right by 18, times [0x009B3A68]) is taken at once
// (0x00778250 with no time); +0x2C1 and +0x2C3 take the lane and the
// answer is the byte +0x50. Thiscall, plain `ret`.
using Spawn778820RandomFn = int(int range);

unsigned char WRoadNav::CanTrafficSpawn() {
    if (this->field_50 == 0) {
        return 0;
    }
    unsigned char* const segment =
        reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + this->segmentIndex * 0x16;
    const int side = static_cast<signed char>(this->segmentEnd);
    const unsigned char flags = segment[0xa];
    if ((flags & 0x1) != 0 || (flags & 0x2) != 0) {
        return 0;
    }
    if ((flags & 0x40) != 0 && side == 0) {
        return 0;
    }
    const unsigned char forward = side == 1 ? 1 : 0;
    const unsigned char end =
        ai::WRoadSegment::IsProfileReversed(
            reinterpret_cast<const ai::WRoadSegment*>(segment), side);
    unsigned char* const profile =
        reinterpret_cast<unsigned char*>(ai::WRoadSegment::ProfileForEnd(
            reinterpret_cast<const ai::WRoadSegment*>(segment), side));
    const int count = RoadLaneProfile::TrafficLaneCount(
        reinterpret_cast<const RoadLaneProfile*>(profile), static_cast<unsigned char>(end ^ forward));
    if (count == 0) {
        return 0;
    }
    const int pick = ::nfs::CodeAt<Spawn778820RandomFn>(0x0045da30u)(count);
    const int lane = reinterpret_cast<const RoadLaneProfile*>(profile)->NthTrafficLane(pick,
                                                            forward, end);
    const int raw = At<int>(profile, 0x4 + lane * 4) >> 18;
    const float offset = static_cast<long double>(raw) *
                         NFS_OBJ(roadLaneProfileScale);
    ChangeLanes(ReadWord(offset), 0u);
    const unsigned char answer = this->field_50;
    reinterpret_cast<unsigned char&>(this->field_2c3) = static_cast<unsigned char>(lane);
    reinterpret_cast<unsigned char&>(this->field_2c1) = static_cast<unsigned char>(lane);
    return answer;
}

}  // namespace nfs::world

// zWorld2.obj: whether a point lies on the road navigator's cookie trail.

namespace nfs::world {
// 0x00778E50, 289 bytes. WRoadNav::IsPointInCookieTrail. Needs a trail at
// +8. The point's (first stack word) X and Z must lie in the box +0x68 /
// +0x70 widened by the margin (second, 0x0045F9F0); the closest cookie ahead
// (0x0076EED0 with 0, the trail's first word, 0) must not be before +4. On
// that cookie (0x007698A0) the point's Y must equal itself clamped to its
// +0x34 plus or minus [0x00890DA4], and the point's side offset from the
// cookie's centre +0x30/+0x38 across its direction +0x10/+0x14 (the X
// difference narrowed, the Z one left wide) must equal itself clamped to
// -margin + +0x20 .. margin + +0x24 (0x00402060 both times). Thiscall,
// `ret 0x8`.
using Trail778e50InsideFn = int(const float* low, const float* high,
                                const float* point, float margin);

bool WRoadNav::IsPointInCookieTrail(const float* point, float margin) {
    if (this->cookieTrail == nullptr) {
        return false;
    }
    float flat[2];
    ::nfs::CopyWords(&flat[0], &point[0], 1);
    ::nfs::CopyWords(&flat[1], &point[2], 1);
    if (::nfs::Named<Trail778e50InsideFn>(&::nfs::math::PointInsideGrownRange)(
            trailMinimum,
            trailMaximum, flat, margin) == 0) {
        return false;
    }
    void* const trail = this->cookieTrail;
    const int index = ClosestCookieAhead(point, nullptr, static_cast<int>(At<unsigned>(trail, 0x0)), 0);
    if (index < this->field_4) {
        return false;
    }
    unsigned char* const cookie = reinterpret_cast<unsigned char*>(
        static_cast<CookieTrail*>(trail)->NthOldest(index));
    const float high =
        Wide(At<float>(cookie, 0x34)) + NFS_OBJ(earlySharedFloatFive);
    const float low =
        Wide(At<float>(cookie, 0x34)) - NFS_OBJ(earlySharedFloatFive);
    if (!(point[1] ==
          ::nfs::Named<::nfs::math::LargerThenCappedFn>(&::nfs::math::LargerThenCapped)(point[1], low, high))) {
        return false;
    }
    volatile float dx = Wide(flat[0]) - At<float>(cookie, 0x30);
    const long double dz = Wide(flat[1]) - At<float>(cookie, 0x38);
    volatile float side =
        Wide(dx) * At<float>(cookie, 0x14) - dz * At<float>(cookie, 0x10);
    const float top = Wide(margin) + At<float>(cookie, 0x24);
    const float bottom = Wide(At<float>(cookie, 0x20)) - margin;
    const float clamped_side = side;
    return side == ::nfs::Named<::nfs::math::LargerThenCappedFn>(&::nfs::math::LargerThenCapped)(clamped_side,
                                                          bottom, top);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x0077BA80, 49 bytes. WRoadNav::SnapToSelectableLane: the lane offset
// for the segment +0x8E (signed short), the direction byte +0x8C and the
// bits +0x2C4 (0x0076E340, thiscall on this, `ret 0xC`, float in st(0))
// goes to WRoadNav::ChangeLanes 0x00778250 (thiscall on this, `ret 0x8`)
// rounded by `fstp DWORD`, with 0 for the time -- the `push 0x0` above the
// first call is the second word of the second one. thiscall, bare `ret`.

void WRoadNav::SnapToSelectableLane() {
    const float offset = SnapForSegment(ReadWord(this->laneOffset),
        static_cast<int>(this->segmentIndex),
        static_cast<int>(this->segmentEnd));
    ChangeLanes(ReadWord(offset), 0u);
}

}  // namespace nfs::world

namespace nfs::world {
namespace {

}  // namespace

// 0x0077BAC0, 216 bytes. WRoadNav::Reverse. Nothing happens when +0x51
// and the byte at 0x009B3829 are set, the navigator is not going the wrong
// way (0x00765FD0) and the mode +0x7C is 2 or 4. Otherwise the progress
// +0x90 becomes 1 - itself (1.0 at 0x0089096C), the side byte +0x8C flips,
// and on the segment +0x8E (0x16-byte records at [0x009B38C0]) both bounds
// are set at the offset +0x2C4, read once (0x0076F4A0 sides 0 and 1), both
// control points (0x0076F140 sides 1 and 0), the splines rebuilt
// (0x00765C30) and evaluated (0x007753E0). The cookie record [+0x08], when
// there is one, is reset to (0, -1), +0x04 cleared and the cookie trail
// updated over 3.0 (0x0076EC70). Thiscall, `ret`.
void WRoadNav::Reverse() {
    if (this->field_51 != 0 &&
        NFS_OBJ(bss_009B3829, .field_00) != 0 &&
        !IsWrongWay()) {
        const int mode = this->field_7c;
        if (mode == 2 || mode == 4) {
            return;
        }
    }
    this->segmentProgress = static_cast<float>(
        static_cast<long double>(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) -
        this->segmentProgress);
    this->segmentEnd =
        static_cast<unsigned char>(this->segmentEnd ^ 1u);
    void* const segment = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) +
                          static_cast<int>(this->segmentIndex) * 0x16;
    const unsigned offset = ReadWord(this->laneOffset);
    SetBoundPos(segment, offset, 0);
    SetBoundPos(segment, offset, 1);
    SetControlPos(segment, 1);
    SetControlPos(segment, 0);
    RebuildSplines(segment);
    EvaluateSplines(segment);
    ClearCookieTrail();
    UpdateCookieTrail(0x40400000u);
}

}  // namespace nfs::world

// zWorld2.obj: the road navigator's drag lane decision.

namespace nfs::world {
namespace {
// The same lane table walk as 0x00786330: byte +0 the lane count, byte +1
// the split, one word per lane from +4, read from the far end when
// reversed.
unsigned DecisionLaneWord(unsigned char* lanes, int lane, bool reversed) {
    const int index = reversed ? At<unsigned char>(lanes, 0x0) - lane - 1
                               : lane;
    return At<unsigned>(lanes, 0x4 + index * 4);
}

long double DecisionLaneOffset(unsigned char* lanes, int lane, bool reversed) {
    const int split = reversed ? At<unsigned char>(lanes, 0x0) -
                                     At<unsigned char>(lanes, 0x1)
                               : At<unsigned char>(lanes, 0x1);
    long double offset =
        static_cast<long double>(
            static_cast<int>(DecisionLaneWord(lanes, lane, reversed)) >> 18) *
        NFS_OBJ(roadLaneProfileScale);
    if (lane < split) {
        offset = -offset;
    }
    return offset;
}

}  // namespace

// 0x0077BF60, 939 bytes. WRoadNav::ChangeDragDecision. Only on a segment
// (+0x8E) with bit 1 of +0xA. The record at the far end of the current side
// (+0x8C) lists its segments from +0x12 (count +0x10); the forward vector of
// the current segment (0x00764AD0, scaled by [0x00890DA8] on side 1,
// normalised by 0x00762300) is compared with each other listed segment that
// has bits 1 and 0x8000 of +0xA, entered on the side whose start word
// matches the record's +0xC. A candidate on the requested side (the cross
// product times -1 for a positive direction, 1 for a negative one, not
// below zero) whose forward dot is above the best so far (from 0.7) wins.
// On the winner the lane walk runs from the near edge in the direction to
// the first lane whose kind [0x008B5AA0 + 4 * +0x80] allows, else the
// split; its offset becomes +0x2C4, +0x2C8 and +0x2CC, the side and the
// winner's +8 word go to +0x8C and +0x8E, and the navigator is re-seated
// (0x0076F140, 0x0076F4A0, 0x00765C30, 0x0077BCD0 with 0.1, 0x007753E0).
// The third float handed to 0x0077BCD0 is never written by the original;
// it is zeroed here. Thiscall, `ret 0x4`, 1 on a change.
using Decision77bf60NormaliseFn = long double(float* vector);

bool WRoadNav::ChangeDragDecision(int direction) {
    unsigned char* const segment =
        reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + this->segmentIndex * 0x16;
    const int index = this->segmentIndex;
    if ((At<unsigned char>(segment, 0xa) & 0x1) == 0) {
        return false;
    }
    const unsigned base = ::nfs::world::PublishedRoadNetwork().nodes;
    unsigned records[2];
    records[0] =
        (static_cast<unsigned>(At<unsigned short>(segment, 0x0)) << 5) + base;
    records[1] =
        (static_cast<unsigned>(At<unsigned short>(segment, 0x2)) << 5) + base;
    const int far_side = static_cast<signed char>(this->segmentEnd) ^ 1;
    unsigned char* const current =
        reinterpret_cast<unsigned char*>(records[far_side]);
    float forward[3];
    forward[2] = 0.0f;
    ai::WRoadSegment::ForwardVector(reinterpret_cast<ai::WRoadSegment*>(segment),
                                   far_side ^ 1, forward);
    if (far_side == 1) {
        forward[0] = Wide(forward[0]) * NFS_OBJ(earlySharedFloatNegativeOne);
        forward[1] = Wide(forward[1]) * NFS_OBJ(earlySharedFloatNegativeOne);
    }
    ::nfs::Named<Decision77bf60NormaliseFn>(&::nfs::world::Normalize_762300)(forward);

    int best_side = 0;
    float best_dot = 0.7f;
    unsigned char* best = nullptr;
    const float sign = direction < 0 ? 1.0f : -1.0f;
    const int listed = At<unsigned char>(current, 0x10);
    for (int k = 0; k < listed; ++k) {
        const int other = At<unsigned short>(current, 0x12 + k * 2);
        if (other == index) {
            continue;
        }
        unsigned char* const candidate =
            reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + other * 0x16;
        if ((At<unsigned char>(candidate, 0xa) & 0x1) == 0 ||
            ((At<unsigned short>(candidate, 0xa) >> 15) & 1u) == 0) {
            continue;
        }
        const int side = At<short>(current, 0xc) ==
                                 At<unsigned short>(candidate, 0x0)
                             ? 1
                             : 0;
        float heading[2];
        ai::WRoadSegment::ForwardVector(reinterpret_cast<ai::WRoadSegment*>(candidate),
                                       side, heading);
        if (side == 0) {
            heading[0] = Wide(heading[0]) * NFS_OBJ(earlySharedFloatNegativeOne);
            heading[1] = Wide(heading[1]) * NFS_OBJ(earlySharedFloatNegativeOne);
        }
        ::nfs::Named<Decision77bf60NormaliseFn>(&::nfs::world::Normalize_762300)(heading);
        const long double cross = (Wide(heading[1]) * forward[0] -
                                   Wide(heading[0]) * forward[1]) *
                                  sign;
        if (!(cross >= NFS_OBJ(sharedFloatZero))) {
            continue;
        }
        const long double dot =
            Wide(heading[1]) * forward[1] + Wide(heading[0]) * forward[0];
        if (best_dot < dot) {
            best_dot = static_cast<float>(dot);
            best_side = side;
            best = candidate;
        }
    }
    if (best == nullptr) {
        return false;
    }

    const int row = At<short>(best, 0x8);
    const unsigned flags = At<unsigned short>(best, 0xa);
    const bool bit =
        ((best_side == 0 ? flags >> 10 : flags >> 9) & 1u) != 0;
    const bool reversed = (best_side == 1) != bit;
    const unsigned record =
        (static_cast<unsigned>(At<unsigned short>(
             best, static_cast<unsigned>(best_side * 2)))
         << 5) +
        ::nfs::world::PublishedRoadNetwork().nodes;
    unsigned char* lanes = reinterpret_cast<unsigned char*>(NFS_AT(defaultRoadLaneProfile));
    if (record != 0) {
        const short table = At<short>(reinterpret_cast<void*>(record), 0xe);
        if (table >= 0) {
            lanes = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().profiles) + table * 0x40;
        }
    }
    const int count = At<unsigned char>(lanes, 0x0);
    int end = -1;
    int lane = count - 1;
    if (direction >= 0) {
        end = count;
        lane = 0;
    }
    const int split = reversed ? count - At<unsigned char>(lanes, 0x1)
                               : At<unsigned char>(lanes, 0x1);
    if (lane == end) {
        lane = split;
    } else {
        const unsigned allowed =
            ::nfs::OpaqueAt<const unsigned>(NFS_AT(rdata_008B5AA0))[this->laneType];
        for (;;) {
            if ((allowed &
                 (1u << (DecisionLaneWord(lanes, lane, reversed) & 0xfu))) !=
                0) {
                break;
            }
            lane += direction;
            if (lane == end) {
                lane = split;
                break;
            }
        }
    }
    const float offset = DecisionLaneOffset(lanes, lane, reversed);
    this->laneOffset = offset;
    this->laneTarget = offset;
    this->laneStart = offset;
    this->segmentEnd = static_cast<unsigned char>(best_side);
    this->segmentIndex = static_cast<short>(row);
    SetControlPos(best, 0);
    SetBoundPos(best, ReadWord(offset), 0);
    RebuildSplines(best);
    FindClosestOnSpline(
        position,
        forward,
        &segmentProgress,
        0.1f, static_cast<unsigned>(row));
    EvaluateSplines(best);
    return true;
}

}  // namespace nfs::world

// zWorld2.obj: the road navigator's drag lane change.

namespace nfs::world {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

float FloatFromWord(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

// The lane table: byte +0 the lane count, byte +1 the split, then one word
// per lane (low four bits the lane kind, the top fourteen its offset). A
// reversed walk reads the words from the far end.
unsigned DragLaneWord(unsigned char* lanes, int lane, bool reversed) {
    const int index = reversed ? At<unsigned char>(lanes, 0x0) - lane - 1
                               : lane;
    return At<unsigned>(lanes, 0x4 + index * 4);
}

unsigned DragLaneBit(unsigned char* lanes, int lane, bool reversed) {
    return 1u << (DragLaneWord(lanes, lane, reversed) & 0xfu);
}

long double DragLaneOffset(unsigned char* lanes, int lane, bool reversed) {
    const int split = reversed ? At<unsigned char>(lanes, 0x0) -
                                     At<unsigned char>(lanes, 0x1)
                               : At<unsigned char>(lanes, 0x1);
    long double offset =
        static_cast<long double>(
            static_cast<int>(DragLaneWord(lanes, lane, reversed)) >> 18) *
        NFS_OBJ(roadLaneProfileScale);
    if (lane < split) {
        offset = -offset;
    }
    return offset;
}

}  // namespace

// 0x00786330, 956 bytes. WRoadNav::ChangeDragLanes. The lane table comes
// from the navigator's segment (+0x8E into the 0x16-byte segments at
// [0x009B38C0], side +0x8C picking the word at side*2 into the 0x20-byte
// records at [0x009B38BC], whose +0xE short indexes the 0x40-byte tables at
// [0x009B38B8]; a null record or a negative index takes the table at
// 0x009B3830). The walk is reversed when the segment's bit (0x400 of +0xA
// on side 0, 0x200 otherwise) differs from "side is 0". The target offset
// is +0x2C4, or, with no direction and a vehicle at +0x84 (+0x4C slot 1,
// then 0x54) whose position (slot 0x20) seats a scratch navigator
// (0x0077B9E0, +0x51 = [0x009B3829] != 0, 0x007862D0 with +0xBC and 1.0f,
// destroyed by 0x0076E220), that navigator's +0x2C4. The first lane from
// the split whose kind is in the mask [0x008B5AC0 + 4 * +0x80] starts the
// search; then every such lane whose offset minus the target stays within
// the best distance so far becomes the pick. With a direction the lanes
// from pick + direction onward are walked while their kind is allowed by
// [0x008B5AA0 + 4 * +0x80]; the first one also in the mask, if it is not
// the pick itself, is taken at once, otherwise a drag decision
// (0x0077BF60) may settle it. The lane offset goes to 0x00778250 with 0.
// The original's eax is left over from either callee and no caller reads
// it. Thiscall, `ret 0x4`.
using ChangeDrag786330VehicleFn = void* NFS_THISCALL(void* self);
namespace {
struct TemporaryPlacement {
    WRoadNav* nav;
    void* body;
    void* bodyTable;
    const float* heading;
    unsigned* target;
    unsigned char raceFilter;
    volatile bool armed;
};

void DestroyTemporary(void* payload) {
    auto& placement = *static_cast<TemporaryPlacement*>(payload);
    if (placement.armed) {
        placement.armed = false;
        placement.nav->Destroy();
    }
}

void PlaceTemporary(void* payload) {
    auto& placement = *static_cast<TemporaryPlacement*>(payload);
    WRoadNav* const nav = placement.nav;
    nav->field_51 = placement.raceFilter;
    void* const position = At<ChangeDrag786330VehicleFn*>(placement.bodyTable, 0x20)(placement.body);
    WRoadNav::InitializeAtPoint(nav, reinterpret_cast<unsigned>(position),
        reinterpret_cast<unsigned>(placement.heading), 0, 0x3f800000u);
    if (nav->field_50 != 0) *placement.target = ReadWord(nav->laneOffset);
    // 0x786459 disarms the temporary before its ordinary destructor call.
    placement.armed = false;
    nav->Destroy();
}
}  // namespace

void WRoadNav::ChangeDragLanes(int direction) {
    unsigned char* const segment =
        reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + this->segmentIndex * 0x16;
    const int side = static_cast<signed char>(this->segmentEnd);
    const unsigned record =
        (static_cast<unsigned>(
             At<unsigned short>(segment, static_cast<unsigned>(side * 2)))
         << 5) +
        ::nfs::world::PublishedRoadNetwork().nodes;
    unsigned char* lanes = reinterpret_cast<unsigned char*>(NFS_AT(defaultRoadLaneProfile));
    if (record != 0) {
        const short index =
            At<short>(reinterpret_cast<void*>(record), 0xe);
        if (index >= 0) {
            lanes = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().profiles) + index * 0x40;
        }
    }
    const bool first_side = side == 0;
    const unsigned flags = At<unsigned short>(segment, 0xa);
    const bool bit =
        ((side == 0 ? flags >> 10 : flags >> 9) & 1u) != 0;

    unsigned target = ReadWord(this->laneOffset);
    if (direction == 0) {
        void* const vehicle = this->vehicle;
        if (vehicle != nullptr) {
            void* const part = static_cast<unsigned char*>(vehicle) + 0x4c;
            void* const owner =
                Slot<ChangeDrag786330VehicleFn>(part, 0x4)(part);
            if (owner != nullptr) {
                void* const body =
                    Slot<ChangeDrag786330VehicleFn>(owner, 0x54)(owner);
                if (body != nullptr) {
                    WRoadNav temporary;
                    WRoadNav* const nav = &temporary;
                    nav->Initialize();
                    const unsigned char raceFilter =
                        NFS_OBJ(bss_009B3829, .field_00) != 0;
                    void* const bodyTable = *static_cast<void**>(body);
                    TemporaryPlacement placement{nav, body, bodyTable, &field_bc,
                                                  &target, raceFilter, true};
                    platform::RunWithRuntimeCleanup(PlaceTemporary,
                                                    DestroyTemporary, &placement);
                }
            }
        }
    }

    const bool reversed = bit != first_side;
    int lane = reversed ? At<unsigned char>(lanes, 0x0) -
                              At<unsigned char>(lanes, 0x1)
                        : At<unsigned char>(lanes, 0x1);
    const unsigned kind = this->laneType;
    const unsigned mask =
        ::nfs::OpaqueAt<const unsigned>(NFS_AT(roadLaneTypeMasks))[kind];
    while ((mask & DragLaneBit(lanes, lane, reversed)) == 0) {
        ++lane;
    }
    long double best = DragLaneOffset(lanes, lane, reversed) -
                       FloatFromWord(target);
    best = __builtin_fabsl(best);
    const int count = At<unsigned char>(lanes, 0x0);
    for (int i = 0; i < count; ++i) {
        if ((mask & DragLaneBit(lanes, i, reversed)) == 0) {
            continue;
        }
        volatile float distance = DragLaneOffset(lanes, i, reversed) -
                                  FloatFromWord(target);
        long double clamped = -best;
        if (distance > clamped) {
            clamped = distance;
        }
        if (best < clamped) {
            clamped = best;
        }
        if (distance == clamped) {
            lane = i;
            best = __builtin_fabsl(static_cast<long double>(distance));
        }
    }

    if (direction != 0) {
        const int pick = lane;
        bool taken = false;
        int next = pick + direction;
        if (next < count) {
            while (next >= 0) {
                const unsigned lane_bit =
                    DragLaneBit(lanes, next, reversed);
                if ((::nfs::OpaqueAt<const unsigned>(NFS_AT(rdata_008B5AA0))[kind] &
                     lane_bit) == 0) {
                    break;
                }
                if ((mask & lane_bit) != 0) {
                    if (next != pick) {
                        lane = next;
                        taken = true;
                    }
                    break;
                }
                next += direction;
                if (next >= count) {
                    break;
                }
            }
        }
        if (!taken &&
            ChangeDragDecision(direction)) {
            return;
        }
    }
    volatile float offset = DragLaneOffset(lanes, lane, reversed);
    ChangeLanes(ReadWord(offset), 0u);
}

}  // namespace nfs::world

