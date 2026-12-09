#include "game/world/collision/wcollisionmgr.h"
#include "game/ai/pursuit/helicopter_vehicle_internal.h"
#include "core/hook.h"

namespace nfs::ai {
using namespace helicopter_detail;

struct AIVehicleHelicopter::Sight {
    bool hidden;
    void* perpetrator;
    const Vector* seen;
    const Vector* origin;
    Vector forward;
    Vector toward;
    volatile float roundedDistance;
    unsigned rangeWord;
};

bool AIVehicleHelicopter::IsHiddenTarget(Sight& sight, void* target) {
    auto& record = *static_cast<Target*>(target);
    sight.seen = &record.position;
    sight.hidden = false;
    sight.perpetrator = nullptr;
    auto* const object = static_cast<RegistryOwner*>(record.object);
    if (object != nullptr) {
        sight.perpetrator = stl::SortedFindValue8(object->registry, CodeAddress(0x004037e0u));
        if (sight.perpetrator != nullptr &&
            TableOf<PerpetratorTable>(sight.perpetrator).hidden(sight.perpetrator) != 0) {
            sight.hidden = true;
            return hiddenTargetLatch != 0;
        }
    }
    return false;
}

unsigned AIVehicleHelicopter::ReadSightRange(Sight& sight) {
    void* const goals = GoalsPart(*this);
    // 41711B..41712B: hold the table, clear the latch, then load the slot.
    const GoalsTable& table = TableOf<GoalsTable>(goals);
    hiddenTargetLatch = 0;
    if (table.pursuitCount(goals) != 0) {
        // The native call remains unconditional even for a missing perpetrator.
        auto* const pursuit = static_cast<Pursuit*>(
            TableOf<PerpetratorTable>(sight.perpetrator).pursuit(sight.perpetrator));
        if (pursuit != nullptr) {
            auto* const attributes = static_cast<SightAttributes*>(pursuit->attributes);
            const unsigned range = LoadWord(attributes->sightRange);
            if (!Less(Float(range), Constant(NFS_AT(sharedFloatZero)))) return range;
        }
    }
    return 0x437a0000u;
}

void AIVehicleHelicopter::ReadSightDirection(Sight& sight) {
    void* holder = VehicleHolder(*this);
    void* body = TableOf<VehicleTable>(holder).body(holder);
    sight.origin = TableOf<BodyTable>(body).position(body);
    holder = VehicleHolder(*this);
    body = TableOf<VehicleTable>(holder).body(holder);
    TableOf<BodyTable>(body).forward(body, Coordinates(sight.forward));
    Round(sight.toward.x, static_cast<long double>(sight.seen->x) - sight.origin->x);
    Round(sight.toward.y, static_cast<long double>(sight.seen->y) - sight.origin->y);
    Round(sight.toward.z, static_cast<long double>(sight.seen->z) - sight.origin->z);
}

bool AIVehicleHelicopter::HasClearSightLine(Sight& sight) {
    const long double distance = math::UMath_Normalize(Coordinates(sight.toward));
    Round(sight.roundedDistance, distance);
    if (!AtMost(distance, Constant(NFS_AT(data_008EB30C)))) {
        const volatile float range = Float(sight.rangeWord);
        if (!Less(sight.roundedDistance, range)) return false;
        const long double dot =
            (static_cast<long double>(sight.forward.z) * sight.toward.z +
             static_cast<long double>(sight.forward.y) * sight.toward.y) +
            static_cast<long double>(sight.toward.x) * sight.forward.x;
        if (!Greater(dot, Constant(NFS_AT(sharedFloatZero)))) return false;
    }

    // Capture the segment before AmIinATunnel can mutate either borrowed point.
    volatile float segment[8];
    const unsigned originZ = LoadWord(sight.origin->z);
    const unsigned originX = LoadWord(sight.origin->x);
    const unsigned originY = LoadWord(sight.origin->y);
    StoreWord(segment[0], originX);
    StoreWord(segment[1], originY);
    StoreWord(segment[2], originZ);
    StoreWord(segment[3], 0x3f800000u);
    const unsigned targetY = LoadWord(sight.seen->y);
    Round(segment[5], static_cast<long double>(Float(targetY)) +
        Constant(NFS_AT(sharedUnitAndBaseInterface)));
    StoreWord(segment[4], LoadWord(sight.seen->x));
    StoreWord(segment[6], LoadWord(sight.seen->z));
    StoreWord(segment[7], 0x3f800000u);
    if (world::AmIinATunnel(reinterpret_cast<const void*>(NFS_AT(bss_00919650)), 1) != 0)
        return false;

    alignas(4) unsigned char hitInfo[0x58];
    world::Construct_4048c0(hitInfo);
    unsigned filter[2] = {0u, 3u};
    // Existing world-query boundary: thiscall, three words, RET12; EAX tested.
    using Hit = int NFS_THISCALL(void*, const float*, void*, int);
    return world::WCollisionMgr::CheckSegment(filter, const_cast<const float*>(segment), hitInfo, 1) == 0;
}

unsigned char AIVehicleHelicopter::RetainLastSighting(Sight& sight) {
    if (sight.hidden) {
        hiddenTargetLatch = 1;
        return 0;
    }
    const long double closeRange = Constant(NFS_AT(data_008EB30C));
    if (!Greater(closeRange + closeRange, sight.roundedDistance)) return 0;
    const auto& previous = *reinterpret_cast<const Vector*>(const_cast<const float*>(lastSeenTarget));
    return Less(math::SquaredDistance_401930(Coordinates(*sight.seen), Coordinates(previous)),
        Constant(NFS_AT(rdata_00890F8C))) ? 1 : 0;
}

unsigned char AIVehicleHelicopter::CanSeeTarget(void* target) {
    Sight sight;
    if (IsHiddenTarget(sight, target)) return 0;
    sight.rangeWord = ReadSightRange(sight);
    ReadSightDirection(sight);
    if (!HasClearSightLine(sight)) return RetainLastSighting(sight);
    // Interleaved raw reads/stores preserve an aliased target position.
    StoreWord(lastSeenTarget[0], LoadWord(sight.seen->x));
    StoreWord(lastSeenTarget[1], LoadWord(sight.seen->y));
    StoreWord(lastSeenTarget[2], LoadWord(sight.seen->z));
    return 1;
}

unsigned char NFS_THISCALL HelicopterCanSeeTarget(void* pursuitPart, void* target) {
    void* heldTarget = target;
    asm volatile("" : "+r"(heldTarget) :: "memory");
    return Owner(pursuitPart).CanSeeTarget(heldTarget);
}
}

NFS_BIND_CODE(0x004170d0, nfs::ai::HelicopterCanSeeTarget);
NFS_DIAGNOSTIC_CODE(0x004170d0, nfs::ai::HelicopterCanSeeTarget);
