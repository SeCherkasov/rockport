#include "game/world/weather/rain_frame.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/matrices/matrix.h"
#include "game/math/vectors/spanvector.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/sine.h"
#include "game/math/native_transcendentals.h"
#include "core/hook.h"
#include <algorithm>
#include <bit>
#include <cstring>
namespace nfs::math {
void NormaliseThree(float*, const float*);
void fInvertMatrix(float*, const float*);
int ArcSine_45dd10(float);
} // namespace nfs::math
namespace nfs::world {
namespace {
using math::Calculation;
using math::StoreCalculation32;
template <class Real> Calculation R(Calculation value) { return math::RoundCalculation<Real>(value); }
template <class Real> float F(Calculation value) { return StoreCalculation32(R<Real>(value)); }
template <class Real> Calculation Random(RainFrameRuntime& runtime, float span) {
    return math::RandomScaledFrom_45d9e0(span, &runtime.randomSeed);
}
template <class Real> void Wind(RainFrameState& s, RainFrameRuntime& rt) {
    float degrees;
    if (rt.services.WindDegrees(rt.eye, degrees)) {
        const int turns = math::IntegerConversion::ToInt32(R<Real>(Calculation(degrees) * 65536)) / 360;
        s.windDirection[0] = StoreCalculation32(math::SineOfPackedAngle(static_cast<unsigned short>(turns)));
        s.windDirection[1] = StoreCalculation32(math::CosineOfPackedAngle(turns));
        s.windDirection[2] = 0;
    }
    for (unsigned i = 0; i < 3; ++i)
        s.windDirection[i] = F<Real>(Calculation(s.windDirection[i]) * .01f);
    math::eMulVector3(s.windDirection, s.inverse, s.windDirection);
    switch (rt.driftPhase) {
    case 0:
        s.wait = F<Real>(Calculation(rt.seconds) + s.wait);
        if (s.wait >= s.delay)
            rt.driftPhase = 1;
        break;
    case 1:
        s.wait = 0;
        s.delay = F<Real>(Random<Real>(rt, 5) + 1);
        rt.driftPhase = 2;
        s.driftTarget[0] = F<Real>(R<Real>(Random<Real>(rt, .05f) - .025f) * 25);
        s.driftTarget[2] = 0;
        s.driftTarget[1] = F<Real>(R<Real>(Random<Real>(rt, .05f) - .025f) * 25);
        for (unsigned i = 0; i < 3; ++i)
            s.driftTarget[i] = F<Real>(Calculation(s.driftTarget[i]) + s.windDirection[i]);
        break;
    case 2:
        for (unsigned i = 0; i < 2; ++i) {
            const float delta = F<Real>(Calculation(s.driftTarget[i]) - s.driftVelocity[i]);
            s.driftVelocity[i] = F<Real>(R<Real>(Calculation(delta) * rt.seconds) + s.driftVelocity[i]);
        }
        rt.driftClock = F<Real>(Calculation(rt.driftClock) + rt.seconds);
        if (rt.driftClock >= 1) {
            rt.driftClock = 0;
            rt.driftPhase = 0;
        }
        break;
    }
}
template <class Real> void ResetScatter(RainFrameState& s, RainFrameRuntime& rt) {
    const auto& p = rt.parameters;
    s.weights[0] = p.scatterWeight;
    s.weights[1] = F<Real>(Calculation(p.scatterWeight) * .5f);
    std::copy_n(p.emitterDirection, 3, s.direction);
    std::copy_n(p.scatterWidths, 3, s.scatterWidths);
    s.scatterBases[0] = p.scatterBases[0];
    if (!(rt.previousScatterBase == p.scatterBases[0])) {
        for (unsigned group = 0; group < 2; ++group)
            for (unsigned j = 0; j < 10; ++j) {
                auto* out = s.gusts[group * 10 + j];
                for (unsigned axis = 0; axis < 2; ++axis) {
                    const float span = s.scatterWidths[group * 4 + axis];
                    out[axis] = F<Real>(Random<Real>(rt, span) - R<Real>(Calculation(span) * .5f));
                }
                out[2] = F<Real>(-Random<Real>(rt, s.scatterWidths[group * 4 + 2]) - s.scatterBases[group]);
                out[3] = std::bit_cast<float>(0xc7c34ff3u);
            }
        rt.previousScatterBase = p.scatterBases[0];
    }
    const auto slope = R<Real>(R<Real>(1 - Calculation(rt.shelterFraction)) * p.driftFactor);
    s.drift.factors[0] = StoreCalculation32(slope);
    s.quotas[0] = unsigned(math::IntegerConversion::ToInt32(R<Real>(Calculation(s.drift.baseAngle) * slope)));
}
template <class Real> void Run(RainFrameState& s, RainFrameRuntime& rt) {
    if (rt.gameMode != 6 || rt.paused != 0)
        return;
    const auto& p = rt.parameters;
    auto amount = R<Real>(Calculation(rt.seconds) * 30);
    if (amount > 1)
        amount = 1;
    const auto rest = R<Real>(1 - amount);
    const float fade = F<Real>(1 - R<Real>(R<Real>(rest * rest) * rest));
    float position[3], direction[3], scaled[3], turn[16];
    const auto* target = rt.focus.Target();
    const int focusKind = rt.focus.Kind();
    if (focusKind == 1 && target) {
        std::copy_n(target->basis, 16, s.basis);
        std::copy_n(target->position, 3, position);
        std::copy_n(target->basis, 3, direction);
        if (rt.focus.Flag() != 0)
            for (unsigned i = 0; i < 3; ++i) {
                scaled[i] = F<Real>(Calculation(direction[i]) * 10);
                position[i] = F<Real>(Calculation(position[i]) - scaled[i]);
            }
    } else {
        std::copy_n(rt.cameraMatrix, 16, s.basis);
        s.basis[12] = s.basis[13] = s.basis[14] = 0;
        s.basis[15] = 1;
        std::copy_n(rt.cameraMatrix + 20, 3, direction);
        for (unsigned i = 0; i < 3; ++i) {
            scaled[i] = F<Real>(Calculation(direction[i]) * p.ahead);
            position[i] = F<Real>(Calculation(rt.eye[i]) + scaled[i]);
        }
    }
    s.roofProbe[0] = rt.eye[0];
    s.roofProbe[1] = rt.eye[1];
    s.solidRoof = s.otherRoof = 0;
    float nearest = 9999;
    for (const int kind : {3, 4, 5, 7}) {
        const auto* zone = rt.services.FindZone(s.roofProbe, kind);
        if (zone && zone->height > position[2] && (kind == 3 || zone->height < nearest)) {
            if (kind != 7)
                nearest = zone->height;
            s.roof = zone;
            (kind == 3 ? s.solidRoof : s.otherRoof) = 1;
        }
    }
    math::fInvertMatrix(s.inverse, s.basis);
    UpdateRainDrift(s, rt);
    StoreRainDrift(s.drift, 0, p.driftFactor);
    s.quotas[0] = static_cast<unsigned>(s.drift.angles[0]);
    if (rt.focus.Kind() == 1) {
        math::eMulVector3(s.wind, s.inverse, rt.up);
        for (unsigned i = 0; i < 3; ++i)
            s.wind[i] = F<Real>(Calculation(s.wind[i]) * p.windScale);
        s.wind[1] = 0;
        const auto length = math::Length3(s.wind);
        s.windLength = StoreCalculation32(length);
        if (length > 1) {
            s.windLength = 1;
            math::NormaliseThree(s.wind, s.wind);
        }
    } else
        s.wind[0] = s.wind[1] = s.wind[2] = 0;
    if (rt.resetScatter != 0)
        ResetRainScatter(s, rt);
    math::NormaliseThree(direction, direction);
    const float lean = F<Real>(R<Real>(R<Real>(Calculation(direction[2]) + direction[1]) * 0) + direction[0]);
    unsigned heading = 0x4000u - unsigned(math::ArcSine_45dd10(lean));
    if (direction[1] < 0)
        heading = 0xfbb4u - heading;
    math::eCreateRotationZ(turn, heading);
    turn[12] = position[0];
    turn[13] = position[1];
    turn[14] = position[2];
    turn[15] = 1;
    std::copy_n(turn, 16, s.basis);
    auto& previous = rt.previousHeadings[rt.view != 1];
    float delta = F<Real>(Calculation(static_cast<unsigned short>(previous - heading)));
    previous = static_cast<unsigned short>(heading);
    if (delta >= 32768)
        delta = F<Real>(Calculation(delta) - 65536);
    if (delta > 400)
        delta = 400;
    else if (delta < -400)
        delta = -400;
    s.maxX = F<Real>(R<Real>(Calculation(p.width) * .5f) + p.centerX);
    s.minX = F<Real>(R<Real>(Calculation(p.width) * -.5f) + p.centerX);
    s.maxY = F<Real>(R<Real>(Calculation(p.depth) * .5f) + p.centerY);
    s.minY = F<Real>(R<Real>(Calculation(p.depth) * -.5f) + p.centerY);
    std::swap(s.front, s.rear);
    const unsigned gap = 350u - (s.quotas[1] + s.quotas[0]);
    if (gap != 0) {
        for (unsigned i = 0; i < 2; ++i)
            if (s.quotas[i] >= gap) {
                s.quotas[i] -= gap;
                break;
            }
    } else {
        for (unsigned i = 0; i < 2; ++i)
            if (s.quotas[i] <= gap + 350) {
                s.quotas[i] += gap;
                break;
            }
    }
    const bool settled = s.counts[0] == s.quotas[0] && s.counts[1] == s.quotas[1];
    s.sheltered = s.solidRoof != 0 || s.otherRoof != 0;
    s.roofProbe[0] = position[0];
    s.roofProbe[1] = position[1];
    if (rt.view == 1)
        rt.publishedShelter = s.sheltered;
    s.shelterCopy = s.sheltered;
    s.falling = 0;
    for (unsigned i = 0; i < s.drops.size(); ++i) {
        auto& drop = s.drops[i];
        const unsigned group = drop.group, lane = drop.lane;
        auto* top = s.points[s.front][i * 2].value;
        auto* tail = s.points[s.rear][i * 2].value;
        if (drop.state == 0) {
            ++s.falling;
            const auto push = R<Real>(Calculation(delta) * .00005f);
            top[1] = F<Real>(R<Real>(push * top[0]) + top[1]);
            const auto rise = R<Real>(R<Real>(push * tail[0]) + tail[1]);
            tail[1] = StoreCalculation32(rise);
            const float weight = s.weights[lane + group * 2];
            const float spreadY = F<Real>(Calculation(weight) * s.driftVelocity[1]);
            const float spreadZ = F<Real>(Calculation(weight) * s.driftVelocity[2]);
            const auto* gust = s.gusts[i % 10 + group * 10];
            const auto gx = R<Real>(R<Real>(Calculation(weight) * s.driftVelocity[0]) + gust[0]);
            const auto gy = R<Real>(Calculation(spreadY) + gust[1]);
            const float gz = F<Real>(Calculation(spreadZ) + gust[2]);
            const float dx = F<Real>(gx * fade);
            const auto dy = R<Real>(gy * fade);
            const float dz = F<Real>(Calculation(gz) * fade);
            const auto cx = R<Real>(Calculation(s.wind[0]) + tail[0]);
            const float ny = F<Real>(rise + s.wind[1]);
            const float nz = F<Real>(Calculation(s.wind[2]) + tail[2]);
            const float nx = F<Real>(cx + dx);
            top[0] = nx;
            const float ny2 = F<Real>(Calculation(ny) + dy);
            top[1] = ny2;
            const auto height = R<Real>(Calculation(nz) + dz);
            top[2] = StoreCalculation32(height);
            if (height < 0) {
                drop.state = 1;
                --s.falling;
            } else if (nx > s.maxX) {
                top[0] = F<Real>(Calculation(nx) - p.width);
                tail[0] = F<Real>(Calculation(tail[0]) - p.width);
            } else if (nx < s.minX) {
                top[0] = F<Real>(Calculation(nx) + p.width);
                tail[0] = F<Real>(Calculation(p.width) + tail[0]);
            } else if (ny2 > s.maxY) {
                top[1] = F<Real>(Calculation(ny2) - p.depth);
                tail[1] = F<Real>(Calculation(tail[1]) - p.depth);
            } else if (ny2 < s.minY) {
                top[1] = F<Real>(Calculation(ny2) + p.depth);
                tail[1] = F<Real>(Calculation(p.depth) + tail[1]);
            }
        } else if (drop.state <= 2) {
            if (!settled)
                for (unsigned k = 0; k < 2; ++k)
                    if (group != k && s.counts[k] < s.quotas[k]) {
                        --s.counts[group];
                        drop.group = static_cast<unsigned char>(k);
                        ++s.counts[k];
                        break;
                    }
            if (drop.group == 1) {
                if (drop.state == 1) {
                    top[2] = F<Real>(Random<Real>(rt, p.height) + p.heightBias);
                    drop.state = 2;
                }
            } else {
                if (drop.state == 1) {
                    top[2] = F<Real>(Calculation(p.height) + top[2]);
                    tail[2] = F<Real>(Calculation(p.height) + tail[2]);
                }
                drop.state = 0;
                ++s.falling;
            }
        }
        if (s.sheltered != 0) {
            if (drop.state == 0)
                --s.falling;
            --s.counts[drop.group];
            drop.group = 1;
            ++s.counts[1];
            drop.state = 2;
        }
    }
}
} // namespace
void UpdateRainFrame(RainFrameState& state, RainFrameRuntime& runtime) {
    math::WithPrecision([&]<class Real>() { Run<Real>(state, runtime); });
}
void UpdateRainDrift(RainFrameState& state, RainFrameRuntime& runtime) {
    math::WithPrecision([&]<class Real>() { Wind<Real>(state, runtime); });
}
void ResetRainScatter(RainFrameState& state, RainFrameRuntime& runtime) {
    math::WithPrecision([&]<class Real>() { ResetScatter<Real>(state, runtime); });
}
} // namespace nfs::world

#if defined(__x86_64__)
NFS_BIND_CODE(0x00757770, nfs::world::UpdateRainFrame);
NFS_DIAGNOSTIC_CODE(0x00757770, nfs::world::UpdateRainFrame);
NFS_BIND_CODE(0x00753b50, nfs::world::UpdateRainDrift);
NFS_DIAGNOSTIC_CODE(0x00753b50, nfs::world::UpdateRainDrift);
NFS_BIND_CODE(0x0074ab20, nfs::world::ResetRainScatter);
NFS_DIAGNOSTIC_CODE(0x0074ab20, nfs::world::ResetRainScatter);
#endif
