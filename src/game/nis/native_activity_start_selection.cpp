#include <bit>
#include <cstring>

#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/nis/activity_start_selection.h"
#include "game/world/render/matrix_multiply.h"

namespace nfs::nis {
ActivityStartResult SelectActivityStart(ActivityStartSelection& start,
                                        const volatile unsigned& kindWord,
                                        unsigned sceneKey, volatile int& track,
                                        const volatile unsigned& readyWord) {
    const int clock = start.wallClockTicks;
    const float clockScale = start.clockScale;
    const auto time = math::WithPrecision(
        [&]<class Real> { return math::IntegerFloatProduct<Real>(clock, clockScale); });
    const int kind = static_cast<int>(kindWord);
    start.loadAfterTime = math::StoreCalculation32(time);
    start.kind = kind;
    start.loadedScene = sceneKey;
    if ((start.suppressKindOne != 0 && kind == 1) || start.introGate != 0 ||
        start.busy == 1 ||
        (start.allowKindFour == 0 && kind == 4 && start.heightHoldCount <= 0)) {
        start.sceneState = 7;
        return ActivityStartResult::Stopped;
    }
    int matched = -1;
    float score = 75;
    const float turns = std::bit_cast<float>(start.location.renderPosition[4]);
    const int heading = math::WithPrecision([&]<class Real> {
        const auto scaled =
            math::RoundCalculation<Real>(math::Calculation(turns) * start.headingScale);
        return math::IntegerConversion::ToInt32(scaled) / 360;
    });
    auto* marker = anim::ClosestPlaybackMarker(
        start.candidates, sceneKey,
        reinterpret_cast<const float*>(
            const_cast<unsigned*>(start.location.renderPosition)),
        &matched, &score, heading);
    if (marker) {
        const unsigned markerHeading = marker->heading;
        SetActivityRenderStartLocation(start.location, marker->position, markerHeading);
        if (start.heightHoldCount <= 0) {
            if (kindWord == 1u) {
                float point[3];
                volatile math::Calculation negativeY =
                    -math::Calculation(marker->position[1]);
                const unsigned z = std::bit_cast<unsigned>(marker->position[2]);
                const unsigned x = std::bit_cast<unsigned>(marker->position[0]);
                point[0] = math::StoreCalculation32(negativeY);
                std::memcpy(point + 1, &z, sizeof z);
                std::memcpy(point + 2, &x, sizeof x);
                float height = 0;
                if (world::WorldHeightAtPoint(start.location.world, point, &height,
                                              nullptr)) {
                    std::memcpy(marker->position + 2, &height, sizeof height);
                    const unsigned nextHeading = marker->heading;
                    SetActivityRenderStartLocation(start.location, marker->position,
                                                   nextHeading);
                    start.clearSmackables(
                        start.owner,
                        reinterpret_cast<const float*>(
                            const_cast<unsigned*>(start.location.startPosition)),
                        10);
                }
            }
            alignas(16) float spin[16], shift[16], product[16];
            const unsigned active = 1;
            anim::BuildPlaybackOriginMatrices(start.location.origin, start.location.world,
                                              spin, shift, active);
            world::eMulMatrix(product, spin, shift);
            track = math::PickBestAlignedCameraLink(start.cameraGroups, sceneKey, product,
                                                    start.player);
            if (kindWord == 4u) {
                if (!(score < start.kindFourMaximumScore)) {
                    start.sceneState = 7;
                    return ActivityStartResult::Stopped;
                }
                start.becomeAi(start.owner);
                start.sceneState = 5;
                start.scene =
                    start.createScene(start.owner, sceneKey, track, spin, product);
                return ActivityStartResult::CreatedScene;
            }
        }
    }
    start.ready = static_cast<unsigned char>(readyWord);
    if (start.heightHoldCount > 0) start.noPause = 1;
    start.animationKey = sceneKey;
    start.cameraTrack = static_cast<unsigned>(track);
    return ActivityStartResult::Continue;
}
bool ActivityLoadingClockReady(int clock, float scale, float loadAfterTime) {
    return math::WithPrecision([&]<class Real> {
        const auto scaled = math::IntegerFloatProduct<Real>(clock, scale);
        const auto delayed = math::RoundCalculation<Real>(scaled - 2);
        return delayed > loadAfterTime;
    });
}
bool PublishActivityLoadingReady(ActivityStartSelection& start, bool resourcesReady) {
    if (!resourcesReady) return false;
    bool waiting = false;
    if (start.kind == 1 && start.heightHoldCount <= 0) {
        const int clock = start.wallClockTicks;
        const float scale = start.clockScale;
        waiting = !ActivityLoadingClockReady(clock, scale, start.loadAfterTime);
    }
    if (waiting) return false;
    start.sceneState = 3;
    return true;
}
}  // namespace nfs::nis
