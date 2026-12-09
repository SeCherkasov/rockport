#include "game/lua/bindings/native_trigger_placement.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include <bit>
#include <cmath>
namespace nfs::lua {
namespace {
void Aim(world::WRoadNav* nav, const float* position, const float* heading) {
    world::WRoadNav::InitializeAtPoint(nav, position, heading, 0, 1.0f);
    nav->SnapToSelectableLane();
}
unsigned Count(world::WRoadNav* nav, int direction) {
    unsigned count = 0;
    if (world::WRoadNav::StepLane(nav, direction))
        do { ++count; } while (world::WRoadNav::StepLane(nav, direction));
    return count;
}
}
// 60D820: source lookup, real navigator placement/lane walks, normalization,
// chassis-depth displacement, virtual placement and both record triples.
void PlaceScriptRacersOnLanes(const TriggerPlacementSource& source) {
    void* const ctx = source.context;
    float start[3], heading[3];
    source.startPosition(ctx, start);
    source.startHeading(ctx, heading);
    world::WRoadNav* const nav = source.constructProbe(ctx);
    struct Release {
        const TriggerPlacementSource& source;
        world::WRoadNav* nav;
        ~Release() { source.destroyProbe(source.context, nav); }
    } release{source, nav};
    nav->navigationMode = 2;
    nav->field_7c = 4;
    nav->laneType = 6;
    Aim(nav, start, heading);
    const unsigned backward = Count(nav, -1);
    Aim(nav, start, heading);
    const unsigned forward = Count(nav, 1);
    const bool odd = ((forward + backward + 1u) & 1u) != 0;
    for (unsigned i=0; i<2; ++i) {
        race::RacerInfo* const record = source.record(ctx, i);
        const unsigned key = static_cast<volatile race::RacerInfo*>(record)->racerHandle;
        void* const object = source.racerObject(ctx, key);
        void* const carrier = object ? source.placementInterface(ctx, object) : nullptr;
        Aim(nav, start, heading);
        float direction[3];
        math::NormaliseIntoGated(&nav->field_bc, direction);
        if (odd) {
            if (i == 0) {
                if (backward) world::WRoadNav::StepLane(nav, -1);
            } else {
                world::WRoadNav::StepLane(nav, 1);
                if (!backward) world::WRoadNav::StepLane(nav, 1);
            }
        } else if (i == 0) {
            if (std::bit_cast<int>(backward) > std::bit_cast<int>(forward))
                world::WRoadNav::StepLane(nav, -1);
        } else if (std::bit_cast<int>(backward) < std::bit_cast<int>(forward))
            world::WRoadNav::StepLane(nav, 1);
        unsigned scratch[3];
        const volatile unsigned* const point = source.standingPoint(ctx, object, scratch);
        volatile math::Calculation loaded = std::bit_cast<float>(static_cast<unsigned>(point[2]));
        const auto depth = -loaded;
        float carried[3];
        const auto* words = reinterpret_cast<const volatile unsigned*>(nav->position);
        const unsigned x = words[0], y = words[1], z = words[2];
        carried[0] = std::bit_cast<float>(x);
        carried[1] = std::bit_cast<float>(y);
        carried[2] = std::bit_cast<float>(z);
        math::WithPrecision([&]<class Real> {
            for (unsigned j=0; j<3; ++j) {
                auto product = math::RoundCalculation<Real>(math::Calculation(direction[j]) * depth);
                auto sum = math::RoundCalculation<Real>(product + carried[j]);
                if (std::isnan(product) && std::isnan(carried[j])) {
                    const unsigned a = std::bit_cast<unsigned>(math::StoreCalculation32(product));
                    const unsigned b = std::bit_cast<unsigned>(carried[j]);
                    sum = std::bit_cast<float>(math::SelectLoadedFloatNaN(a,b,0));
                }
                carried[j] = math::StoreCalculation32(sum);
            }
        });
        source.place(ctx, carrier, carried, direction);
        auto& live = static_cast<volatile race::RacerInfo&>(*record);
        for (unsigned j=0; j<3; ++j) live.savedPosition[j] = std::bit_cast<unsigned>(carried[j]);
        for (unsigned j=0; j<3; ++j) live.savedHeading[j] = std::bit_cast<unsigned>(direction[j]);
    }
}
void WarpScriptPlayer(const float* position, const float* direction,
                      const TriggerPlacementSource& source) {
    void* const ctx = source.context;
    if (!source.onlinePending(ctx)) {
        source.prepareStreaming(ctx, position);
        if (source.loading(ctx)) {
            source.fade(ctx);
            while (source.loading(ctx)) source.loadingFrame(ctx);
        }
    }
    if (source.userMode(ctx) == 1u) { PlaceScriptRacersOnLanes(source); return; }
    void* const object = source.firstPlayerObject(ctx);
    void* const carrier = source.placementInterface(ctx, object);
    if (carrier) source.place(ctx, carrier, position, direction);
}
}
