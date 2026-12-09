#include "game/ai/pursuit/cop_placement.h"
#include "game/ai/spawn/spawn_runtime.h"
#include "game/sim/random.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/calculation.h"
#include <bit>
#include <cstring>

namespace nfs::math {
void TurnAboutMiddle(float, const void*, void*);
Calculation UMath_Normalize(float*);
} // namespace nfs::math
namespace nfs::ai::cop {
namespace {
void RawTriple(float* output, const float* source) {
    for (unsigned i = 0; i < 3; ++i) {
        unsigned word;
        std::memcpy(&word, source + i, 4);
        std::memcpy(output + i, &word, 4);
    }
}
template <class Real> float Narrow(Real value) {
    volatile float result = value;
    return result;
}
void ReverseHeading(float* heading) {
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 3; ++i)
            heading[i] = Narrow(Real(heading[i]) * -1.0f);
    });
}
template <class Operation> bool WithNavigator(const spawn::NavigatorOwner& owner, Operation operation) {
    world::WRoadNav* navigator = owner.construct(owner.context);
    bool credit = true;
    try {
        const bool result = operation(*navigator);
        credit = false;
        owner.destroy(owner.context, navigator);
        return result;
    } catch (...) {
        if (credit) {
            credit = false;
            owner.destroy(owner.context, navigator);
        }
        throw;
    }
}
unsigned SegmentSide(const world::WRoadNav& navigator) {
    const auto& source = navigator.movementBindings->sampling.road.records;
    const auto* record = source.segments(source.context) + int(navigator.segmentIndex) * 22;
    unsigned short flags;
    std::memcpy(&flags, record + 10, 2);
    return (~(unsigned(flags) >> 5) ^ (unsigned(flags) >> 1)) & 1u;
}
void Seat(world::WRoadNav& navigator, const float* point, const float* heading, bool side) {
    world::WRoadNav::SetPathPolicy(&navigator, 0);
    navigator.navigationMode = 2;
    navigator.field_53 = static_cast<unsigned char>(side);
    world::WRoadNav::InitializeAtPoint(&navigator, point, heading, 0, 0);
}
struct RouteVectors {
    float heading[3], target[3], point[3], place[3];
    float distance;
};
void ReadRouteVectors(RouteVectors& out, const float* from, const float* target) {
    math::WithPrecision([&]<class Real>() {
        // The publications remain interleaved with source reads.
        std::memcpy(out.point, from, 4);
        unsigned y;
        std::memcpy(&y, from + 1, 4);
        std::memcpy(out.target, target, 4);
        const Real x = Real(out.target[0]) - out.point[0];
        std::memcpy(out.point + 1, &y, 4);
        unsigned z;
        std::memcpy(&z, from + 2, 4);
        out.heading[0] = Narrow(x);
        std::memcpy(out.target + 1, target + 1, 4);
        std::memcpy(out.point + 2, &z, 4);
        const Real yy = Real(out.target[1]) - out.point[1];
        std::memcpy(out.target + 2, target + 2, 4);
        out.heading[1] = Narrow(yy);
        out.heading[2] = Narrow(Real(out.target[2]) - out.point[2]);
        out.distance = Narrow(Real(math::LengthOf_410180(out.heading)));
    });
}
bool TryRoute(CopPlacementContext& context, PlacementDriver& driver, PlacementSubject& subject, bool ahead,
              bool& side, PlacementMover& mover) {
    const float* from = driver.Position();
    const float* target = subject.Position();
    RouteVectors vectors;
    ReadRouteVectors(vectors, from, target);
    const unsigned draw = sim::SimulationRandom::Shared().Next();
    const float turn = math::WithPrecision([&]<class Real>() {
        return Real(static_cast<int>(draw)) * 0x1p-16f > 0.5f ? std::bit_cast<float>(0xbe2aaaabu)
                                                              : std::bit_cast<float>(0x3e2aaaabu);
    });
    math::TurnAboutMiddle(turn, vectors.heading, vectors.heading);
    return WithNavigator(context.navigator, [&](world::WRoadNav& navigator) {
        side = ahead;
        if (!ahead) {
            world::WRoadNav* current = driver.Road();
            side = current && SegmentSide(*current) != 0;
        }
        Seat(navigator, vectors.point, vectors.heading, side);
        if (navigator.field_50 == 0)
            return false;
        navigator.field_53 = static_cast<unsigned char>(SegmentSide(navigator));
        navigator.Advance(std::bit_cast<unsigned>(vectors.distance), vectors.heading, 0);
        // Capture all components before publishing the admission point.
        const float x = navigator.position[0], z = navigator.position[2], y = navigator.position[1];
        vectors.place[2] = z;
        vectors.place[0] = x;
        vectors.place[1] = y;
        if (!spawn::CheckPosition(context.admission, vectors.place, 0, 0, 0, true))
            return false;
        navigator.Reverse();
        return mover.PlaceAtNavigator(navigator);
    });
}
bool TryFallback(CopPlacementContext& context, PlacementPursuit& related, bool side, PlacementMover& mover) {
    PlacementSubject& owner = *related.Subject();
    float target[3];
    RawTriple(target, owner.Position());
    float heading[3]{};
    if (const float* source = owner.BodyDirection())
        RawTriple(heading, source);
    heading[1] = 0;
    const bool shortHeading = math::LengthOf_410180(heading) < 1.0f;
    if (!(shortHeading && owner.FillSteering(heading)))
        math::UMath_Normalize(heading);
    float front[3], disc[3], place[3];
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 3; ++i)
            front[i] = Narrow(Real(heading[i]) * 200.0f + target[i]);
    });
    const float* drawn = sim::SimulationRandom::DrawDiscPoint(disc);
    math::WithPrecision([&]<class Real>() {
        RawTriple(target, drawn);
        const Real x = Real(target[0]) * 190.0f, y = Real(target[1]) * 190.0f;
        const float z = Narrow(Real(target[2]) * 190.0f);
        place[0] = Narrow(Real(front[0]) + x);
        place[1] = Narrow(y + front[1]);
        place[2] = Narrow(Real(z) + front[2]);
    });
    return WithNavigator(context.navigator, [&](world::WRoadNav& navigator) {
        Seat(navigator, place, heading, side);
        if (navigator.field_50 == 0 ||
            !spawn::CheckPosition(context.admission, navigator.position, 0, 0, 0, true))
            return false;
        return mover.PlaceAtNavigator(navigator);
    });
}
} // namespace
// 0x41EED0: the owner supplies lifetime; road placement and admission are direct.
bool FindPursuitSpawnPosition(CopPlacementContext& context, SpawnPositionRequest& request) {
    PlacementSubject* selected = request.pursuit->Subject();
    if (!selected)
        return false;
    PlacementSubject& subject = *selected;
    float* heading = request.heading;
    const bool reverse = request.distance < 0;
    RawTriple(heading, subject.BodyDirection());
    if (reverse) {
        ReverseHeading(heading);
        request.distance =
            math::WithPrecision([&]<class Real>() { return Narrow(Real(request.distance) * -1.0f); });
    }
    return WithNavigator(context.navigator, [&](world::WRoadNav& navigator) {
        const int permission = subject.SpawnPermission();
        if (permission > 0)
            navigator.field_51 = context.settings.shortcutPermission ? 1 : 0;
        else if (permission == 0) {
            navigator.field_51 = 0;
            navigator.field_52 = 0;
            navigator.field_53 = 1;
        }
        world::WRoadNav::SetPathPolicy(&navigator, 0);
        navigator.navigationMode = 2;
        const float* origin = subject.Position();
        world::WRoadNav::InitializeAtPoint(&navigator, origin, heading, 0, 0);
        if (navigator.field_50 == 0) {
            if (navigator.field_53 == 0)
                return false;
            navigator.field_53 = 0;
            world::WRoadNav::InitializeAtPoint(&navigator, origin, heading, 0, 0);
            if (navigator.field_50 == 0)
                return false;
        }
        navigator.Advance(std::bit_cast<unsigned>(request.distance), heading, 0);
        RawTriple(request.spot, navigator.position);
        RawTriple(heading, &navigator.field_bc);
        const bool bounded = context.settings.skipRoute == 0 && context.settings.unboundedSpawns == 0;
        if (!spawn::CheckPosition(context.admission, request.spot, 0, 0, 0, bounded))
            return false;
        if (!bounded)
            ReverseHeading(heading);
        return true;
    });
}
// 0x430E60: selected road, forward placement, route and disc fallback converge
// on the same reset/activation/attachment transaction.
bool PlaceVehicleInPursuit(CopPlacementContext& context, PursuitPlacementRequest& request) {
    const bool modeOne = context.settings.mode == 1;
    PursuitPlacementVehicle* heldVehicle = request.vehicle;
    PlacementMover& mover = heldVehicle->Mover();
    sim::SimulationRandom::Shared().Next();
    PlacementPursuit& pursuit = *request.pursuit;
    bool placed;
    if (pursuit.Kind() == 2) {
        unsigned segment = 0, direction = 0, progress = 0;
        placed = spawn::GetSpawnLocation(context.candidates, reinterpret_cast<short*>(&segment),
                                         reinterpret_cast<signed char*>(&direction), &progress);
        if (placed) {
            placed = mover.HasPatrolInterface();
            if (placed)
                mover.PlaceOnRoad(segment, direction, progress);
        }
    } else if (modeOne) {
        float point[3], heading[3];
        const float distance = math::WithPrecision(
            [&]<class Real>() { return Narrow(Real(context.settings.baseSpawnDistance) + 80.0f); });
        SpawnPositionRequest spawn{&pursuit, point, heading, distance};
        placed = FindPursuitSpawnPosition(context, spawn) && mover.PlaceAtPoint(point, heading);
    } else {
        PlacementSubject& subject = *pursuit.Subject();
        PlacementDriver& driver = subject.Driver();
        PlacementPursuit* related = driver.Pursuit();
        const bool ahead = related && related->Kind() == 2;
        bool side = ahead;
        placed = context.settings.skipRoute == 0 && TryRoute(context, driver, subject, ahead, side, mover);
        if (!placed)
            placed = TryFallback(context, *related, side, mover);
        if (placed)
            heldVehicle = request.vehicle;
    }
    if (placed) {
        heldVehicle->Reset();
        mover.Activate();
        pursuit.Attach(*heldVehicle);
        ++context.activeCars;
    }
    return placed;
}
} // namespace nfs::ai::cop
