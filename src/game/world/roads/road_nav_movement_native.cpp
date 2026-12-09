#include "game/world/roads/wroadnav.h"
#include "game/math/legacy/rawmath.h"
#include <bit>
#include <cstring>
namespace nfs::world {
namespace {
template <class Real> float Narrow(Real value) {
    volatile float slot = value;
    return slot;
}
void* Link(WRoadNav& nav, short index) {
    const auto& source = nav.movementBindings->sampling.road.records;
    return const_cast<unsigned char*>(source.segments(source.context)) + std::ptrdiff_t(index) * 22;
}
// 7660A0 stores elapsed but divides the original unrounded sum.
bool Lerp(WRoadNav& nav, float step) {
    return math::WithPrecision([&]<class Real>() {
        if (nav.laneChangeDuration <= 0)
            return false;
        const Real now = Real(step) + Real(nav.laneChangeElapsed);
        nav.laneChangeElapsed = Narrow(now);
        const Real fraction = now / Real(nav.laneChangeDuration);
        if (fraction < Real(1)) {
            nav.laneOffset =
                Narrow((Real(nav.laneTarget) - Real(nav.laneStart)) * fraction + Real(nav.laneStart));
            return true;
        }
        nav.laneChangeDuration = 0;
        nav.laneOffset = Narrow(Real(nav.laneTarget));
        nav.laneChangeElapsed = 0;
        nav.laneStart = Narrow(Real(nav.laneTarget));
        return true;
    });
}
} // namespace
void WRoadNav::RefreshBothEnds(void* link) {
    const unsigned held = std::bit_cast<unsigned>(laneOffset);
    SetBoundPos(link, held, 0);
    SetBoundPos(link, held, 1);
    SetControlPos(link, 1);
    SetControlPos(link, 0);
    RebuildSplines(link);
}
// 7755A0: carry the unconsumed distance across directed segment boundaries.
void WRoadNav::AdvanceAlongLink(unsigned distanceWord, const float* heading) {
    math::WithPrecision([&]<class Real>() {
        unsigned remainingWord = distanceWord;
        void* link = nullptr;
        float ratio = 0;
        for (;;) {
            const short index = segmentIndex;
            link = Link(*this, index);
            const Real dx = Real(field_d4) - Real(field_c8), dy = Real(field_d8) - Real(field_cc),
                       dz = Real(field_dc) - Real(field_d0);
            const Real span = Real(math::SquareRootRaw(Narrow((dz * dz + dy * dy) + dx * dx)));
            const float travelled = Real(.01f) > span ? .01f : Narrow(span);
            ratio = Narrow(Real(std::bit_cast<float>(remainingWord)) / Real(travelled));
            const Real hx = Real(heading[0]), hy = Real(heading[1]), hz = Real(heading[2]);
            const float reach = Narrow(math::SquareRootRaw(Narrow((hx * hx + hy * hy) + hz * hz)));
            if (Real(ratio) + Real(segmentProgress) <= Real(1))
                break;
            Lerp(*this, Narrow((Real(1) - Real(segmentProgress)) * Real(travelled)));
            float carried = laneOffset;
            const signed char mirrored = static_cast<signed char>(segmentEnd);
            const int kind = navigationMode;
            signed char fresh = 0;
            unsigned short picked;
            if (kind == 2 && reach == 0) {
                float turn[3];
                for (unsigned i = 0; i < 3; ++i) {
                    const int axis = *(static_cast<signed char*>(link) + (mirrored ? 0x10 : 0x13) + i);
                    turn[i] = Narrow(Real(axis) * Real(mirrored ? -1.0f / 127 : 1.0f / 127));
                }
                if (!mirrored)
                    for (float& value : turn)
                        value = Narrow(-Real(value));
                picked = static_cast<unsigned short>(ChooseNextSegment(
                    this, turn, &carried, reinterpret_cast<signed char*>(&segmentEnd), &fresh));
            } else if (kind == 2 || kind == 3 || kind == 1)
                picked = static_cast<unsigned short>(
                    (kind == 1 ? ChooseTrafficSegment(this, heading, &carried,
                                                      reinterpret_cast<signed char*>(&segmentEnd), &fresh)
                               : ChooseNextSegment(this, heading, &carried,
                                                   reinterpret_cast<signed char*>(&segmentEnd), &fresh)));
            else
                picked = static_cast<unsigned short>(index);
            const short chosen = static_cast<short>(picked);
            if (segmentIndex == chosen && static_cast<signed char>(segmentEnd) == mirrored) {
                field_2c0 = 1;
                if (navigationMode == 1)
                    return;
            }
            segmentIndex = chosen;
            void* const next = Link(*this, chosen);
            if (fresh) {
                std::memcpy(segmentFarEnd, segmentNearEnd, 12);
                if (trailEnabled) {
                    std::memcpy(unk_104, unk_f8, 12);
                    std::memcpy(unk_134, unk_128, 12);
                }
                SetBoundPos(next, std::bit_cast<unsigned>(carried), 0);
                laneOffset = carried;
                laneTarget = carried;
                laneStart = carried;
                SetControlPos(next, 1);
                SetControlPos(next, 0);
                RebuildSplines(next);
            } else
                RefreshBothEnds(next);
            const float left = Narrow((Real(ratio) - (Real(1) - Real(segmentProgress))) * Real(travelled));
            std::memcpy(position, segmentFarEnd, 12);
            remainingWord = std::bit_cast<unsigned>(left);
            segmentProgress = 0;
        }
        const Real reached = Real(ratio) + Real(segmentProgress);
        segmentProgress = Narrow(reached);
        const float progress = Narrow(reached);
        float settled;
        if (reached > Real(0)) {
            settled = progress;
            if (!(progress < 1))
                settled = 1;
        } else
            settled = 0;
        segmentProgress = settled;
        if (Lerp(*this, std::bit_cast<float>(remainingWord)))
            RefreshBothEnds(link);
        EvaluateSplines(link);
    });
}
void WRoadNav::Advance(unsigned distanceWord, const float* heading, unsigned speedWord) {
    if (!field_50)
        return;
    math::WithPrecision([&]<class Real>() {
        float step = 3;
        const float speed = std::bit_cast<float>(speedWord);
        if (speed > 0) {
            const Real scaled = Real(speed) * Real(.03846154f);
            const float rounded = Narrow(scaled);
            if (scaled < Real(3))
                step = 1 > rounded ? 1 : rounded;
        }
        if (!trailEnabled || !cookieTrail) {
            AdvanceAlongLink(distanceWord, heading);
            return;
        }
        const volatile unsigned captured = distanceWord;
        float remaining = std::bit_cast<float>(unsigned(captured));
        if (!(remaining > 0))
            return;
        const float chunk = Narrow(Real(step) * Real(1.1f));
        do {
            const float travelled = chunk < remaining ? chunk : remaining;
            AdvanceAlongLink(std::bit_cast<unsigned>(travelled), heading);
            UpdateCookieTrail(std::bit_cast<unsigned>(step));
            const Real difference = Real(remaining) - Real(travelled);
            remaining = Narrow(difference);
            if (!(difference > 0))
                break;
        } while (true);
    });
}
} // namespace nfs::world
