#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/status/race_publication.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_network_publication.h"
#include "game/ai/vehicles/aivehiclehuman.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "game/world/roads/road_nav_with_cookies.h"
#include "game/race/infractions/infraction_tracker.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::ai {
void NFS_THISCALL Update_42f140(void*, unsigned);
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using Value = long double NFS_THISCALL(void*, unsigned);
using Distance = long double(const void*, const void*);
unsigned RoundedWord(long double value) {
    unsigned word;
    asm volatile("fstps %[word]" : [word] "=m"(word) : "t"(value) : "st", "memory");
    return word;
}
void Occlusion(world::WRoadNav* nav, unsigned word) {
    // Native pushes a full EAX after SETNE AL, although the provider consumes AL.
    nav->UpdateOccluded(static_cast<unsigned char>(word));
}
}
struct AIVehicleHuman::Navigation {
    void* target;
    world::WRoadNav* nav;
    void* table;
    unsigned speedWord;
    float position[3];
    float reach;
    bool advance;
    world::WRoadNavWithCookies probe;
    volatile bool constructed;
};
void AIVehicleHuman::ToggleSteering() {
    void* const steering = &field_7cc;
    if (Global<volatile unsigned char>(NFS_AT(data_0090D5FA)) != 0) {
        const auto& callbacks = driver::TableOf<driver::SteeringTable>(steering);
        const unsigned previous = callbacks.active(steering);
        callbacks.setActive(steering, driver::ReplaceLowByte(previous,
            static_cast<unsigned char>(previous) == 0 ? 1 : 0));
        Global<volatile unsigned char>(NFS_AT(data_0090D5FA)) = 0;
    }
}
void AIVehicleHuman::GatherNavigation(Navigation& operation) {
    void* const vehicle = driver::VehicleAI(this);
    void* const state = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    driver::TableOf<driver::StateTable>(state).position(state, operation.position);
    void* const owner = driver::TableOf<driver::VehicleTable>(vehicle).owner(vehicle);
    operation.target = driver::TableOf<copcar::OwnerTable>(owner).body(owner);
    operation.speedWord = RoundedWord(driver::TableOf<driver::BodyTable>(operation.target).speed(operation.target));
    void* const fresh = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    operation.table = reinterpret_cast<void*>(
        driver::TableOf<driver::StateTable>(fresh).raceMode(fresh) == 1
        ? NFS_AT(data_008EB434, 0x64) : NFS_AT(data_008EB434, 0x50));
    operation.advance = false;
    operation.nav = static_cast<world::WRoadNav*>(driver::TableOf<driver::VehicleTable>(vehicle).navigation(vehicle));
}
void AIVehicleHuman::DestroyNavigationProbe(void* payload) {
    auto& operation = *static_cast<Navigation*>(payload);
    if (operation.constructed) {
        operation.constructed = false;
        operation.probe.Destroy();
    }
}
void AIVehicleHuman::RunNavigationProbe(void* payload) {
    auto& operation = *static_cast<Navigation*>(payload);
    world::WRoadNav* const nav = operation.nav;
    operation.probe.Initialize();
    const unsigned filter = static_cast<unsigned>(nav->field_7c);
    asm volatile("" : : "r"(filter) : "memory");
    operation.constructed = true;
    asm volatile("" : : : "memory");
    auto& probe = operation.probe.nav;
    probe.navigationMode = 2;
    world::WRoadNav::SetPathPolicy(&probe, filter);
    const bool sighted = nav->field_51 != 0;
    const unsigned laneType = nav->laneType;
    probe.laneType = laneType;
    probe.field_51 = sighted && Global<volatile unsigned char>(NFS_AT(bss_009B3829)) != 0 ? 1 : 0;
    const unsigned char flag52 = nav->field_52;
    const unsigned char flag54 = nav->field_54;
    probe.field_52 = flag52;
    probe.field_54 = flag54;
    const float* const point = driver::TableOf<driver::BodyTable>(operation.target).position(operation.target);
    world::WRoadNav::InitializeAtPoint(&probe, reinterpret_cast<unsigned>(point),
        reinterpret_cast<unsigned>(operation.position), 0, 0x3f800000u);
    if (probe.field_50 != 0) {
        const int segment = probe.segmentIndex;
        const auto* const records = reinterpret_cast<const unsigned char*>(::nfs::world::VolatileRoadNetwork().segments);
        if ((records[segment * 0x16 + 0xa] & 1) == 0 &&
            world::WRoadNav::IsSegmentInCookieTrail(nav, segment, 0) == 0 &&
            !nav->IsSegmentInPath(static_cast<unsigned>(segment))) {
            Occlusion(&probe, 0);
            if (probe.field_4c < operation.reach) operation.advance = true;
        }
    }
    operation.constructed = false;
    operation.probe.Destroy();
}
void AIVehicleHuman::UpdateNavigation(Navigation& operation) {
    world::WRoadNav* const nav = operation.nav;
    if (nav->navigationMode == 0) { operation.advance = true; return; }
    const unsigned valueWord = RoundedWord(CodeAt<Value>(0x006533b0u)(operation.table, operation.speedWord));
    const float value = driver::Float(valueWord);
    const float* const point = driver::TableOf<driver::BodyTable>(operation.target).position(operation.target);
    const long double distance = CodeAt<Distance>(0x004100a0u)(nav->position, point);
    bool off = false;
    if (distance < value) {
        if (nav->field_2c0 == 0) {
            const unsigned delta = RoundedWord(driver::Wide(value) - distance);
            nav->Advance(delta, operation.position, valueWord);
        }
    } else if (distance > Global<const float>(NFS_AT(rdata_008906CC))) off = true;
    void* const vehicle = driver::VehicleAI(this);
    void* const state = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    const unsigned mode = static_cast<unsigned>(driver::TableOf<driver::StateTable>(state).raceMode(state));
    Occlusion(nav, driver::ReplaceLowByte(mode, mode != 1 ? 1 : 0));
    if (off) { operation.advance = true; return; }
    const long double reach = nav->field_4c;
    operation.reach = driver::Round(reach);
    if (reach > Global<const float>(NFS_AT(earlySharedFloatTwo))) {
        platform::RunWithRuntimeCleanup(RunNavigationProbe, DestroyNavigationProbe, &operation);
    }
}
void AIVehicleHuman::AdvanceNavigation(Navigation& operation) {
    if (!operation.advance) return;
    void* const vehicle = driver::VehicleAI(this);
    driver::TableOf<driver::VehicleTable>(vehicle).setMode(vehicle, 2);
    operation.nav->navigationMode = 2;
    const unsigned distance = RoundedWord(CodeAt<Value>(0x006533b0u)(operation.table, operation.speedWord));
    operation.nav->Advance(distance, operation.position, 0);
    Occlusion(operation.nav, 1);
}
void AIVehicleHuman::UpdatePendingPath(Navigation& operation) {
    void* const world = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    auto* const nav = operation.nav;
    if (world == nullptr ||
        (driver::Cell<unsigned>(world, 0x1960) != 0 && driver::Cell<unsigned char>(world, 0x198a) == 0) ||
        nav->navigationMode == 3 || nav->IsFinding() != 0 || nav->field_50 == 0) return;
    void* const vehicle = driver::VehicleAI(this);
    auto* const goal = static_cast<unsigned char*>(driver::TableOf<driver::VehicleTable>(vehicle).target(vehicle));
    if (goal[0x2c] != 0)
        nav->FindPath(goal + 0x10, reinterpret_cast<const float*>(goal + 0x20), nullptr);
}
void AIVehicleHuman::UpdateDragNavigation(Navigation& operation) {
    void* const vehicle = driver::VehicleAI(this);
    void* const state = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    if (driver::TableOf<driver::StateTable>(state).raceMode(state) == 1) {
        operation.nav->laneType = 2;
        if (IsDragSteering()) {
            driver::TableOf<driver::VehicleTable>(vehicle).command(vehicle);
            driver::TableOf<driver::VehicleTable>(vehicle).setPoint(vehicle, operation.nav->position);
        } else operation.nav->ChangeDragLanes(0);
    } else operation.nav->laneType = 0;
}
void AIVehicleHuman::ReportObservedInfraction() {
    void* const vehicle = driver::VehicleAI(this);
    if (driver::TableOf<driver::VehicleTable>(vehicle).car(vehicle) == nullptr) return;
    void* car = driver::TableOf<driver::VehicleTable>(vehicle).car(vehicle);
    if (driver::TableOf<driver::CarTable>(car).acceptsInfractions(car) == 0) return;
    car = driver::TableOf<driver::VehicleTable>(vehicle).car(vehicle);
    if (driver::TableOf<driver::CarTable>(car).isRoadVehicle(car) == 0) return;
    auto* const road = static_cast<world::WRoadNav*>(driver::TableOf<driver::VehicleTable>(vehicle).road(vehicle));
    if (road->IsOnLegalRoad()) return;
    car = driver::TableOf<driver::VehicleTable>(vehicle).car(vehicle);
    if (driver::TableOf<driver::CarTable>(car).speed(car) < Global<const float>(NFS_AT(earlySharedFloatTwentyFive))) {
        race::InfractionTracker::Current()->Report(0x80);
    }
}
void AIVehicleHuman::UpdateArgument(const volatile unsigned& elapsedWord) {
    ToggleSteering();
    UpdateWrongWay();
    void* const steering = &field_7cc;
    if (static_cast<unsigned char>(driver::TableOf<driver::SteeringTable>(steering).active(steering)) != 0) {
        void* const brain = base.base.base.base.field_e0;
        driver::TableOf<driver::BrainTable>(brain).update(brain);
        AIVehicleRacecar::Update(&base, elapsedWord);
        return;
    }
    base.base.Update(elapsedWord);
    Navigation operation;
    operation.constructed = false;
    GatherNavigation(operation);
    UpdateNavigation(operation);
    AdvanceNavigation(operation);
    UpdatePendingPath(operation);
    UpdateDragNavigation(operation);
    ReportObservedInfraction();
}
__attribute__((naked)) void NFS_THISCALL AIVehicleHuman::Update(unsigned) {
    asm volatile("jmp %P0" : : "i"(&Update_42f140));
}
struct HumanVehicleEntry {
    __attribute__((noipa)) static void Run(AIVehicleHuman* self, const volatile unsigned& elapsed) {
        self->UpdateArgument(elapsed);
    }
};
__attribute__((naked)) void NFS_THISCALL Update_42f140(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P0\n\tleal 8(%%esp), %%esp\n\tret $4"
                 : : "i"(&HumanVehicleEntry::Run));
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x0042f140, nfs::ai::Update_42f140);
NFS_DIAGNOSTIC_CODE(0x0042f140, nfs::ai::Update_42f140);
