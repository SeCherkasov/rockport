#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/math/vectors/spanvector.h"
#include "game/ai/navigation/vehicle_road_navigation_internal.h"
#include "core/hook.h"
namespace nfs::ai {
namespace {
constexpr float nearRoadAnchorDistance = 20.0f;
}

using namespace road_refresh;
bool VehicleRoadNavigation::Gather(Context& state) {
    auto* const aivehicle = &vehicle_;
    state.body = ::nfs::stl::SortedFindValue8(
        Cell<void*>(aivehicle->field_34, 0x4), CodeAddress(0x004039c0u));

    void* const body = state.body;
    // 0x00442452..0x004424CF: how far the body is from +0x1D8.
    const float* const place = TableOf<RoadBodyTable>(body).position(body);
    const float* const mark = &aivehicle->field_1d8;
    state.offset[0] = static_cast<long double>(place[0]) - mark[0];
    state.offset[1] = static_cast<long double>(place[1]) - mark[1];
    const long double wide_z = static_cast<long double>(place[2]) - mark[2];
    state.offset[2] = wide_z;
    volatile float square =
        (wide_z * state.offset[2] + static_cast<long double>(state.offset[1]) * state.offset[1]) +
        static_cast<long double>(state.offset[0]) * state.offset[0];
    const long double distance =
        ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(square);
    state.near = 0;
    if (Less(distance, nearRoadAnchorDistance) &&
        aivehicle->field_190 != 0 &&
        aivehicle->field_478 != 0) {
        state.near = 1;
    }
    const long double since =
        TimeSince(aivehicle->field_110);
    if (state.near != 0 && Less(since, Global<float>(NFS_AT(sharedFloat0p02)))) {
        return false;
    }

    // 0x004424F7..0x0044253A: velocity and speed.
    void* const holder = reinterpret_cast<unsigned char*>(aivehicle) + 0x4c;
    void* const motion = TableOf<RoadHolderTable>(holder).motion(holder);
    TableOf<RoadMotionTable>(motion).velocity(motion, state.velocity);
    volatile float speed_square =
        (static_cast<long double>(state.velocity[2]) * state.velocity[2] +
         static_cast<long double>(state.velocity[1]) * state.velocity[1]) +
        static_cast<long double>(state.velocity[0]) * state.velocity[0];
    state.speed =
        ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(speed_square);

    // 0x0044253A..0x00442598: the driver's answer.
    state.agreed = 0;
    void* const driver = ::nfs::stl::SortedFindValue8(
        Cell<void*>(aivehicle->field_34, 0x4), CodeAddress(0x004037e0u));
    if (driver != nullptr &&
        TableOf<RoadDriverTable>(driver).acceptsRoad(driver) != 0) {
        state.agreed = 1;
    }
    Cell<unsigned char>(aivehicle, 0x191) =
        state.agreed != 0 && Global<unsigned char>(NFS_AT(bss_009B3829)) != 0 ? 1 : 0;
    Cell<unsigned char>(aivehicle, 0x479) =
        state.agreed != 0 && Global<unsigned char>(NFS_AT(bss_009B3829)) != 0 ? 1 : 0;

    return true;
}
void VehicleRoadNavigation::Update() {
    Context state;
    if (!Gather(state)) return;
    const long double waited = TimeSince(Cell<float>(&vehicle_, 0x10c));
    if (state.near && Less(waited, Global<float>(NFS_AT(rdata_00890694))))
        FollowExisting(state);
    else FindRoad(state);
}
void VehicleRoadNavigation::FollowExisting(Context& state) {
    auto* const aivehicle = &vehicle_;
    // 0x004425C6..0x004426A2: the nav under us follows the heading.
    aivehicle->field_110 =
        static_cast<float>(CurrentTime());
    float* const heading = &aivehicle->field_1fc;
    float ahead[3];
    ::nfs::Named<::nfs::math::NormaliseIntoGatedFn>(&::nfs::math::NormaliseIntoGated)(heading, ahead);
    float side[3];
    ::nfs::StoreWord<unsigned>(side, 0x0, Bits(ahead[2]));
    side[1] = 0.0f;
    side[2] = -ahead[0];
    ::nfs::math::UMath_Normalize(side);
    long double along = static_cast<long double>(ahead[1]) * state.offset[1];
    along += static_cast<long double>(state.offset[2]) * ahead[2];
    along += static_cast<long double>(state.offset[0]) * ahead[0];
    volatile float along_word = along;
    if (Greater(along, Global<float>(NFS_AT(earlySharedFloat0p05)))) {
        const long double base = aivehicle->field_404;
        long double across = static_cast<long double>(side[2]) * state.offset[2];
        across += static_cast<long double>(side[1]) * state.offset[1];
        across += static_cast<long double>(side[0]) * state.offset[0];
        auto& nav = Navigator(vehicle_, 0x140);
        volatile float lane = nav.Snap(RoundWord(across + base));
        nav.ChangeLanes(Bits(lane), 0);
        nav.Advance(Bits(along_word), heading, 0);
    }

    // 0x004426A7..0x004426D9: how much faster we go than the gap.
    volatile float length =
        ::nfs::math::LengthOf_410180(state.velocity);
    const float* const end = &aivehicle->field_4c0;
    const long double gap =
        static_cast<long double>(length) -
        ::nfs::sweep06::Distance_4100a0(
            end, &aivehicle->field_1d8);
    volatile float excess = gap;
    if (!Greater(gap, Global<float>(NFS_AT(earlySharedFloat0p05)))) {
        return;
    }

    // 0x004426DF..0x0044273D: the unit vector from +0x4C0 to +0x130.
    volatile float aim_x =
        static_cast<long double>(aivehicle->field_130) - end[0];
    volatile float aim_y =
        static_cast<long double>(aivehicle->field_134) - end[1];
    volatile float aim_z =
        static_cast<long double>(aivehicle->field_138) - end[2];
    float aim[3] = {aim_x, aim_y, aim_z};
    ::nfs::math::UMath_Normalize(aim);

    // 0x0044273F..0x004427C2: the flat side of +0x4E4, the slip.
    float front[3];
    ::nfs::Named<::nfs::math::NormaliseIntoGatedFn>(&::nfs::math::NormaliseIntoGated)(&aivehicle->field_4e4,
                                                 front);
    float made[3];
    const float* const flank = ::nfs::math::Initialize3FirstWord(made, Bits(front[2]), 0.0f, -front[0]);
    long double slip = static_cast<long double>(flank[2]) * state.velocity[2];
    slip += static_cast<long double>(flank[1]) * state.velocity[1];
    slip += static_cast<long double>(flank[0]) * state.velocity[0];
    slip /= state.speed;
    slip *= excess;
    auto& next = Navigator(vehicle_, 0x428);
    volatile float next_lane = next.Snap(RoundWord(Cell<float>(&next, 0x2c4) + slip));

    // 0x004427C6..0x00442806: advance by the excess along the aim.
    long double push = static_cast<long double>(aim[1]) * front[1];
    push += static_cast<long double>(aim[2]) * front[2];
    push += static_cast<long double>(aim[0]) * front[0];
    push *= excess;
    volatile float step = push;
    next.ChangeLanes(Bits(next_lane), 0);
    next.Advance(Bits(step), aim, 0);
    return;
}
void NFS_THISCALL UpdateVehicleRoadNavigation(AIVehicle* vehicle) {
    VehicleRoadNavigation(*vehicle).Update();
}
} // namespace nfs::ai
NFS_BIND_CODE(0x00442420, nfs::ai::UpdateVehicleRoadNavigation);
NFS_DIAGNOSTIC_CODE(0x00442420, nfs::ai::UpdateVehicleRoadNavigation);
