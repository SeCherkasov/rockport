#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/navigation/vehicle_road_navigation_internal.h"
#include "platform/runtime_cleanup.h"
namespace nfs::ai {
using namespace road_refresh;
struct VehicleRoadNavigation::Publication {
    AIVehicle* vehicle;
    RoadWalker* walker;
    world::WRoadNav navigation;
};
void VehicleRoadNavigation::FindRoad(Context& state) {
    auto* const aivehicle = &vehicle_;

    // 0x00442825..0x0044288B: stamp +0x10C; point and velocity.
    aivehicle->field_10c =
        static_cast<float>(CurrentTime());
    void* const body = state.body;
    const float* const point = TableOf<RoadBodyTable>(body).position(body);
    float position[3];
    for (unsigned i = 0; i < 3; ++i) {
        ::nfs::StoreWord<unsigned>(position, i * 4, Bits(point[i]));
    }
    if (Less(state.speed, Global<float>(NFS_AT(sharedUnitAndBaseInterface)))) {
        const float* const way = TableOf<RoadBodyTable>(body).heading(body);
        for (unsigned i = 0; i < 3; ++i) {
            ::nfs::StoreWord<unsigned>(state.velocity, i * 4, Bits(way[i]));
        }
        state.speed = ::nfs::math::LengthOf_410180(state.velocity);
    }

    // 0x0044288B..0x0044290F: direction, reach and span.
    const long double inverse =
        static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / state.speed;
    float direction[3];
    for (unsigned i = 0; i < 3; ++i) {
        direction[i] = static_cast<float>(state.velocity[i] * inverse);
    }
    long double reach_scale = inverse + inverse;
    if (NFS_OBJ(sharedUnitAndBaseInterface, .unity) > reach_scale) {
        reach_scale = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    volatile float reach = reach_scale * state.speed;
    long double span_scale = inverse * NFS_OBJ(sharedFloat90);
    if (NFS_OBJ(earlySharedFloatTwo) > span_scale) {
        span_scale = NFS_OBJ(earlySharedFloatTwo);
    }
    volatile float span = span_scale * state.speed;

    // 0x00442913..0x00442938: the walker, its first byte the answer.
    RoadWalker walker;
    walker.requireNodeFlag15 = state.agreed;
    const int lane_side = aivehicle->field_13e;
    const unsigned node = aivehicle->field_13c;
    if (!walker.Find(position, direction, reach, span, node, lane_side)) {
        return;
    }

    PublishRoad(state, walker);
}
void VehicleRoadNavigation::PublishRoad(Context& state, RoadWalker& walker) {
    auto* const aivehicle = &vehicle_;
    // 0x0044293E..0x004429D9: flags, both navs, node and side.
    Cell<unsigned char>(aivehicle, 0x191) =
        state.agreed != 0 && Global<unsigned char>(NFS_AT(bss_009B3829)) != 0 ? 1 : 0;
    Cell<unsigned char>(aivehicle, 0x192) = 0;
    Cell<unsigned char>(aivehicle, 0x193) = 0;
    Cell<unsigned char>(aivehicle, 0x479) =
        state.agreed != 0 && Global<unsigned char>(NFS_AT(bss_009B3829)) != 0 ? 1 : 0;
    Cell<unsigned char>(aivehicle, 0x47a) = 0;
    Cell<unsigned char>(aivehicle, 0x47b) = 0;
    Seat(&walker.unk_08, Navigator(vehicle_, 0x140));
    Seat(&walker.unk_18, Navigator(vehicle_, 0x428));
    const unsigned short next_node = aivehicle->field_4b6;
    const short next_side = Cell<signed char>(aivehicle, 0x4b4);
    aivehicle->field_13c = next_node;
    aivehicle->field_13e = next_side;

    Publication publication;
    publication.vehicle = aivehicle;
    publication.walker = &walker;
    publication.navigation.Initialize();
    // Native credit is established only after construction succeeds.
    platform::RunWithRuntimeCleanup(PublishFarSpot, ReleaseFarSpot, &publication);
}
void VehicleRoadNavigation::PublishFarSpot(void* payload) {
    auto& publication = *static_cast<Publication*>(payload);
    auto& nav = publication.navigation;
    auto* vehicle = publication.vehicle;
    Seat(&publication.walker->unk_28, nav);
    // X/Y are held before publishing X; Z is then read before publishing Y.
    const unsigned x = Cell<Word>(&nav, 0x98);
    const unsigned y = Cell<Word>(&nav, 0x9c);
    Cell<Word>(vehicle, 0x130) = x;
    const unsigned z = Cell<Word>(&nav, 0xa0);
    Cell<Word>(vehicle, 0x134) = y;
    Cell<Word>(vehicle, 0x138) = z;
    math::NormaliseIntoGated(&nav.field_bc, &vehicle->field_124);
}
void VehicleRoadNavigation::ReleaseFarSpot(void* payload) {
    static_cast<Publication*>(payload)->navigation.Destroy();
}
} // namespace nfs::ai
