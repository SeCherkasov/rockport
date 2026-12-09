#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_navigator_placement.h"
#include "game/world/roads/road_continuation.h"
#include "game/math/legacy/rawmath.h"
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
namespace nfs::world {
// 0x7658A0: publish the policy word and return the incoming value.
unsigned WRoadNav::SetPathPolicy(WRoadNav* self, unsigned policy) {
    *reinterpret_cast<volatile unsigned*>(&self->field_7c) = policy;
    return policy;
}
namespace {
template <class T> T Read(const void* p, std::ptrdiff_t n) {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(p) + n, sizeof value);
    return value;
}
template <class Real> float Narrow(Real value) {
    volatile float slot = value;
    return slot;
}
void Copy(float* to, const float* from) { std::memcpy(to, from, 12); }
RoadLaneProfile* Profile(const RoadProfileSource& source, const unsigned char* nodes, unsigned index) {
    const auto* node = nodes + index * 32;
    const short which = Read<short>(node, 14);
    if (which < 0)
        return source.fallback;
    return reinterpret_cast<RoadLaneProfile*>(
        const_cast<unsigned char*>(source.profiles(source.records.context)) + std::ptrdiff_t(which) * 64);
}
void* Link(WRoadNav& nav) {
    return const_cast<unsigned char*>(nav.movementBindings->sampling.road.records.segments(
               nav.movementBindings->sampling.road.records.context)) +
           std::ptrdiff_t(nav.segmentIndex) * 22;
}
template <class Real> void Place(float* target, const float* node, const float* direction, Real scale) {
    for (unsigned i = 0; i < 3; ++i)
        target[i] = Narrow(Real(direction[i]) * scale + Real(node[i]));
}
template <class Real> Real Distance(const float* from, const float* to, bool called = false) {
    const Real x = Real(from[0]) - Real(to[0]), y = Real(from[1]) - Real(to[1]),
               z = Real(from[2]) - Real(to[2]);
    return Real(math::SquareRootRaw(Narrow(called ? (x * x + z * z) + y * y : (z * z + y * y) + x * x)));
}
template <class Real> Real Floor(Real value) { return Real(.01f) > value ? Real(.01f) : value; }
struct Lanes {
    const unsigned char* profile;
    int count;
    unsigned char flip;
    unsigned mask;
    int Word(int i) const { return Read<int>(profile, 4 + (flip ? count - 1 - i : i) * 4); }
    bool Usable(int i) const { return (mask & (1u << (Word(i) & 15))) != 0; }
    template <class Real> Real Centre(int i, int split, float scale) const {
        Real value = Real(Word(i) >> 18) * Real(scale);
        return i < split ? -value : value;
    }
    template <class Real> Real HalfWidth(int i, float scale) const {
        return Real(int(unsigned(Word(i)) << 14) >> 18) * Real(scale) * Real(.5f);
    }
};
} // namespace
// 0x76F4A0: preserve the wide upper boundary and each binary32 publication.
void WRoadNav::SetBoundPos(void* segment, unsigned offsetWord, unsigned char end) {
    math::WithPrecision([&]<class Real>() {
        const auto& binding = *movementBindings;
        const auto& source = binding.sampling.road;
        void* const context = source.records.context;
        const unsigned char reverse = segmentEnd;
        const bool reversed = reverse != 0;
        const unsigned char side = static_cast<unsigned char>(reversed) ^ end;
        const float* node = reinterpret_cast<const float*>(
            source.records.nodes(context) + unsigned(Read<unsigned short>(segment, side * 2)) * 32);
        const Real sign = reversed ? Real(1) : Real(-1);
        float direction[3];
        constexpr float directionScale = 0x1.020408p-7f;
        direction[0] = Narrow(Real(Read<signed char>(segment, side ? 0x12 : 0x15)) *
                              Real(side ? -directionScale : directionScale));
        direction[1] = 0;
        direction[2] = Narrow(Real(Read<signed char>(segment, side ? 0x10 : 0x13)) *
                              Real(side ? directionScale : -directionScale));
        const volatile unsigned captured = offsetWord;
        const float offset = std::bit_cast<float>(unsigned(captured));
        float placed = offset;
        if (trailEnabled) {
            const float width = field_88;
            const Real half = Real(width) * Real(.5f);
            float low = Narrow(Real(offset) - half);
            Real high = half + Real(offset);
            if (navigationMode != 1) {
                low = Narrow(Real(offset) - Real(2));
                high = Real(offset) + Real(2);
                const auto* profile =
                    Profile(source, source.records.nodes(context), Read<unsigned short>(segment, side * 2));
                Lanes lanes{reinterpret_cast<const unsigned char*>(profile),
                            int(reinterpret_cast<const unsigned char*>(profile)[0]), 0, 0};
                if (lanes.count > 0) {
                    const unsigned word = Read<unsigned short>(segment, 0xa);
                    const unsigned char bit = ((reverse == 0 ? word >> 10 : word >> 9) & 1u);
                    lanes.flip = static_cast<unsigned char>((reversed ? 0 : 1) ^ bit);
                    const int middle = lanes.profile[1];
                    const int split = lanes.flip ? lanes.count - middle : middle;
                    // 76F63E uses the contiguous-run mask table (8B5AA0).
                    lanes.mask = binding.continuation->laneRunMask(context, laneType);
                    const float scale = source.laneScale(context);
                    int best = -1;
                    float bestDistance = 0;
                    for (int i = 0; i < lanes.count; ++i) {
                        if (!lanes.Usable(i))
                            continue;
                        const Real distance = std::abs(Real(offset) - lanes.Centre<Real>(i, split, scale));
                        if (best < 0 || distance < Real(bestDistance)) {
                            bestDistance = Narrow(distance);
                            best = i;
                        }
                    }
                    if (best > -1) {
                        int first = best, last = best;
                        while (first > 0 && lanes.Usable(first - 1))
                            --first;
                        while (last < lanes.count - 1 && lanes.Usable(last + 1))
                            ++last;
                        low = Narrow(lanes.Centre<Real>(first, split, scale));
                        const Real lastCentre = lanes.Centre<Real>(last, split, scale);
                        const float margin = Narrow(Real(width) + Real(1.5f));
                        low = Narrow((Real(low) - lanes.HalfWidth<Real>(first, scale)) + Real(margin));
                        const Real top = (lastCentre + lanes.HalfWidth<Real>(last, scale)) - Real(margin);
                        Real gap = (Real(margin) + Real(margin)) - (top - Real(low));
                        if (Real(0) > gap)
                            gap = 0;
                        const Real spread = gap * Real(.5f);
                        const float spreadRounded = Narrow(spread);
                        high = top + spread;
                        low = Narrow(Real(low) - Real(spreadRounded));
                    }
                    const float ceiling = Narrow(high - Real(.1f));
                    Real clamped = Real(low) + Real(.1f);
                    if (Real(offset) > clamped)
                        clamped = Real(offset);
                    if (Real(ceiling) < clamped)
                        clamped = Real(ceiling);
                    placed = Narrow(clamped);
                }
            }
            Place(end ? unk_104 : unk_f8, node, direction, Real(low) * sign);
            Place(end ? unk_134 : unk_128, node, direction, high * sign);
        }
        Place(end ? segmentFarEnd : segmentNearEnd, node, direction, sign * Real(placed));
    });
}
// 0x76F140: the first scale retains inverse width; the other scales spill it.
void WRoadNav::SetControlPos(void* record, unsigned char side) {
    if (!(Read<unsigned char>(record, 0xb) & 1))
        return;
    math::WithPrecision([&]<class Real>() {
        const auto& source = movementBindings->sampling;
        const unsigned chosen = unsigned(segmentEnd != 0) ^ side, other = chosen == 0 ? 1 : 0;
        const auto* nodes = source.road.records.nodes(source.road.records.context);
        const float* first =
            reinterpret_cast<const float*>(nodes + unsigned(Read<unsigned short>(record, chosen * 2)) * 32);
        const float* second =
            reinterpret_cast<const float*>(nodes + unsigned(Read<unsigned short>(record, other * 2)) * 32);
        float direction[3];
        RoadControlVector(source, record, chosen == 0, direction);
        const Real reference = Distance<Real>(first, second);
        const float length = Real(.01f) > reference ? .01f : Narrow(reference);
        const Real inverse = Real(1) / Real(length);
        const float inverseNarrow = Narrow(inverse);
        const Real reach = Floor(Distance<Real>(segmentFarEnd, segmentNearEnd));
        Place(side ? unk_ec : unk_e0, side ? segmentFarEnd : segmentNearEnd, direction, reach * inverse);
        if (!trailEnabled)
            return;
        const Real reachSecond = Floor(Distance<Real>(unk_104, unk_f8, true));
        const float scaleSecond = Narrow(Real(inverseNarrow) * reachSecond);
        const Real reachThird = Floor(Distance<Real>(unk_134, unk_128, true));
        const Real factorThird = reachThird * Real(inverseNarrow);
        Place(side ? unk_11c : unk_110, side ? unk_104 : unk_f8, direction, Real(scaleSecond));
        Place(side ? unk_14c : unk_140, side ? unk_134 : unk_128, direction, factorThird);
    });
}
void WRoadNav::RebuildSplines(void* record) {
    if (!(Read<unsigned char>(record, 0xb) & 1))
        return;
    const auto set = [](math::USpline& curve, const float* a, const float* b, const float* c,
                        const float* d) {
        curve.SetGeometry(reinterpret_cast<const unsigned*>(a), reinterpret_cast<const unsigned*>(b),
                          reinterpret_cast<const unsigned*>(c), reinterpret_cast<const unsigned*>(d));
    };
    set(splines[0], segmentFarEnd, unk_ec, segmentNearEnd, unk_e0);
    if (trailEnabled) {
        set(splines[1], unk_104, unk_11c, unk_f8, unk_110);
        set(splines[2], unk_134, unk_14c, unk_128, unk_140);
    }
}
void WRoadNav::EvaluateSplines(void* record) {
    if (Read<unsigned char>(record, 0xb) & 1) {
        float first[4], second[4], third[4];
        splines[0].Evaluate(std::bit_cast<unsigned>(segmentProgress), first);
        Copy(position, first);
        splines[0].Tangent(std::bit_cast<unsigned>(segmentProgress), first);
        Copy(segmentDirection, first);
        field_94 =
            std::bit_cast<unsigned>(Narrow(splines[0].CurvatureXZ(std::bit_cast<unsigned>(segmentProgress))));
        if (!trailEnabled)
            return;
        splines[1].Evaluate(std::bit_cast<unsigned>(segmentProgress), second);
        splines[2].Evaluate(std::bit_cast<unsigned>(segmentProgress), third);
        Copy(firstLaneEdge, second);
        Copy(secondLaneEdge, third);
        return;
    }
    field_94 = 0;
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 3; ++i)
            segmentDirection[i] = Narrow(Real(segmentNearEnd[i]) - Real(segmentFarEnd[i]));
    });
    const auto interpolate = [&](const float* right, const float* left, float* out) {
        math::WithPrecision([&]<class Real>() {
            for (unsigned i = 0; i < 3; ++i)
                out[i] = Narrow((Real(left[i]) - Real(right[i])) * Real(segmentProgress) + Real(right[i]));
        });
    };
    interpolate(segmentFarEnd, segmentNearEnd, position);
    if (trailEnabled) {
        interpolate(unk_104, unk_f8, firstLaneEdge);
        interpolate(unk_134, unk_128, secondLaneEdge);
    }
}
void WRoadNav::InitLaneOffset(const float* point) {
    math::WithPrecision([&]<class Real>() {
        void* const link = Link(*this);
        const auto& source = movementBindings->sampling.road;
        float axis[3];
        math::NormaliseIntoGated(segmentDirection, axis);
        const float sideways = Narrow(Real(point[0]) - Real(position[0]));
        const volatile float vertical = Narrow(Real(point[1]) - Real(position[1]));
        const float forward = Narrow(Real(point[2]) - Real(position[2]));
        (void)vertical;
        const float offset = Narrow(Real(axis[2]) * Real(sideways) - Real(forward) * Real(axis[0]));
        SetBoundPos(link, std::bit_cast<unsigned>(offset), 0);
        SetBoundPos(link, std::bit_cast<unsigned>(offset), 1);
        laneStart = offset;
        laneOffset = offset;
        laneTarget = offset;
        if (navigationMode == 1) {
            const int facing = static_cast<signed char>(segmentEnd), away = facing ^ 1;
            const unsigned char same = facing == 1;
            const unsigned bits = Read<unsigned short>(link, 0xa);
            const unsigned nearChoice = ((facing != 0 ? bits >> 9 : bits >> 10) & 1) ^ same,
                           farChoice = ((away != 0 ? bits >> 9 : bits >> 10) & 1) ^ same;
            const auto* nodes = source.records.nodes(source.records.context);
            const auto* near = Profile(source, nodes, Read<unsigned short>(link, facing * 2));
            const auto* far = Profile(source, nodes, Read<unsigned short>(link, away * 2));
            const int countFar = RoadLaneProfile::TrafficLaneCount(far, farChoice),
                      countNear = RoadLaneProfile::TrafficLaneCount(near, nearChoice),
                      count = countNear < countFar ? countNear : countFar;
            if (count > 0) {
                const float scale = source.laneScale(source.records.context);
                bool found = false;
                float best = 0, nearWidth = 0, farWidth = 0;
                for (int i = 0; i < count; ++i) {
                    const int slotNear = RoadLaneProfile::ReverseTrafficLane(near, i, nearChoice);
                    const Real nearValue = Real(Read<int>(near, 4 + slotNear * 4) >> 18) * Real(scale);
                    const int slotFar = RoadLaneProfile::ReverseTrafficLane(far, i, farChoice);
                    const Real farValue = Real(Read<int>(far, 4 + slotFar * 4) >> 18) * Real(scale);
                    const Real centre = (nearValue - farValue) * Real(segmentProgress) + farValue;
                    const float distance = Narrow(std::abs(Real(offset) - centre));
                    if (!found || distance < best) {
                        const float narrowed = Narrow(centre);
                        laneOffset = narrowed;
                        laneTarget = narrowed;
                        field_2c3 = static_cast<signed char>(slotNear);
                        laneStart = narrowed;
                        field_2c1 = static_cast<signed char>(slotNear);
                        best = distance;
                        farWidth = Narrow(farValue);
                        found = true;
                        nearWidth = Narrow(nearValue);
                    }
                }
                SetBoundPos(link, std::bit_cast<unsigned>(nearWidth), 0);
                SetBoundPos(link, std::bit_cast<unsigned>(farWidth), 1);
            }
        }
        SetControlPos(link, 1);
        SetControlPos(link, 0);
        RebuildSplines(link);
        EvaluateSplines(link);
    });
}
} // namespace nfs::world
