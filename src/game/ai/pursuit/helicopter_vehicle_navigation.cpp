#include "game/ai/pursuit/helicopter_vehicle_internal.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/roads/wroadnav.h"

namespace nfs::ai {
using namespace helicopter_detail;

unsigned char AIVehicleHelicopter::ExecuteStartPath(void* pursuitPart, volatile unsigned* arguments) {
    auto& owner = Owner(pursuitPart);
    TableOf<VehicleTable>(&owner).pathMode(&owner, 0);
    void* const navigator = TableOf<VehicleTable>(&owner).navigator(&owner);
    const void* const point = Pointer<const void>(arguments[0]);
    return static_cast<world::WRoadNav*>(navigator)->FindPath(point, nullptr, nullptr);
}

void AIVehicleHelicopter::LiftNavigationPoint(void* navigation,
                                             const volatile unsigned& height) {
    auto& point = static_cast<Navigation*>(navigation)->point;
    const unsigned x = LoadWord(point.x);
    const unsigned y = LoadWord(point.y);
    const unsigned z = LoadWord(point.z);
    const long double raised = static_cast<long double>(Float(y)) + Float(height);
    const VehicleTable& vehicle = TableOf<VehicleTable>(this);
    Vector target;
    StoreWord(target.z, z);
    Round(target.y, raised);
    StoreWord(target.x, x);
    vehicle.target(this, Coordinates(target));
    void* const pursuit = PursuitPart(*this);
    const unsigned liveX = LoadWord(point.x);
    const PursuitTable& table = TableOf<PursuitTable>(pursuit);
    const unsigned liveY = LoadWord(point.y);
    const unsigned liveZ = LoadWord(point.z);
    table.point(pursuit, liveX, liveY, liveZ);
}

void AIVehicleHelicopter::MatchNavigationVelocity(void* navigation, unsigned direct) {
    auto& nav = *static_cast<Navigation*>(navigation);
    void* const pursuit = PursuitPart(*this);
    if (direct == 0 && nav.hasHeading != 0) {
        Vector heading;
        CopyVector(heading, nav.heading);
        math::NormaliseIntoGated(Coordinates(heading), Coordinates(heading));
        void* const holder = SteeringHolder(*this);
        void* const body = TableOf<VehicleTable>(holder).body(holder);
        const Vector* const velocity = TableOf<BodyTable>(body).velocity(body);
        Vector capturedVelocity;
        CopyVector(capturedVelocity, *velocity);
        const long double dot =
            (static_cast<long double>(capturedVelocity.z) * heading.z +
             static_cast<long double>(capturedVelocity.x) * heading.x) +
            static_cast<long double>(capturedVelocity.y) * heading.y;
        if (!Less(dot, Constant(NFS_AT(sharedFloatZero)))) {
            const long double x = static_cast<long double>(heading.x) * dot;
            const PursuitTable& table = TableOf<PursuitTable>(pursuit);
            Vector steer;
            Round(steer.x, x);
            Round(steer.y, static_cast<long double>(heading.y) * dot);
            Round(steer.z, static_cast<long double>(heading.z) * dot);
            table.steer(pursuit, Coordinates(steer));
            return;
        }
    }
    TableOf<PursuitTable>(pursuit).steer(pursuit,
        ::nfs::math::vectorConstants.zeroVector);
}

void AIVehicleHelicopter::ExecuteNavigation(void* pursuitPart, volatile unsigned* arguments) {
    auto& owner = Owner(pursuitPart);
    void* const navigation = Pointer<void>(arguments[0]);
    owner.LiftNavigationPoint(navigation, arguments[1]);
    const unsigned speed = arguments[2];
    TableOf<VehicleTable>(&owner).speed(&owner, speed);
    const unsigned direct = *reinterpret_cast<const volatile unsigned char*>(&arguments[3]);
    owner.MatchNavigationVelocity(navigation, direct);
}
}
