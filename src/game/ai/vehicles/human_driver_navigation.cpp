#include "game/race/status/race_publication.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_network_publication.h"
#include "game/ai/vehicles/aivehiclehuman.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
__attribute__((always_inline)) inline void InitializeWrongWayRoute(
        world::WRoadNav* nav, void* state, const float* heading) {
    // Native407EE7/407EF3/407F0F push these three words before position0C.
    // Its returned point becomes the fourth word consumed by InitRoute.
    asm volatile(
        "pushl $0x3f800000\n\tpushl $0\n\tmovl (%%eax), %%edx\n\t"
        "pushl %%esi\n\tmovl %%eax, %%ecx\n\tcall *0xc(%%edx)\n\t"
        "pushl %%eax\n\tmovl %%edi, %%ecx\n\tcall %c[initialize]"
        : "+a"(state)
        : "D"(nav), "S"(heading), [initialize] "i"(&world::WRoadNav::InitializeAtPoint)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}
}
struct AIVehicleHuman::WrongWayProbe {
    AIVehicleHuman* human;
    void* state;
    float heading[3];
    world::WRoadNav nav;
    volatile bool constructed;
};
void* AIVehicleHuman::WrongWayState() {
    void* const vehicle = driver::VehicleAI(this);
    // Native captures the interface table before clearing the observed flag.
    const auto& callbacks = driver::TableOf<driver::VehicleTable>(vehicle);
    asm volatile("" : : "r"(&callbacks) : "memory");
    field_7e8 = 0;
    asm volatile("" : : : "memory");
    void* const state = callbacks.state(vehicle);
    if (driver::TableOf<driver::DriverStateTable>(state).kind(state) != 1 ||
        driver::TableOf<driver::DriverStateTable>(state).stopped(state) != 0 ||
        driver::TableOf<driver::DriverStateTable>(state).stage(state) != 0) return nullptr;
    void* const race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (race == nullptr || driver::Cell<unsigned>(race, 0x1960) != 1 ||
        driver::Cell<unsigned char>(race, 0x198a) == 0) return nullptr;
    if (driver::TableOf<driver::VehicleTable>(vehicle).navigation(vehicle) == nullptr) return nullptr;
    return state;
}
void AIVehicleHuman::DestroyWrongWayProbe(void* payload) {
    auto& probe = *static_cast<WrongWayProbe*>(payload);
    if (probe.constructed) {
        probe.constructed = false;
        probe.nav.Destroy();
    }
}
void AIVehicleHuman::PublishWrongWay(const WrongWayProbe& probe) {
    // Native407F48 keeps raw route words and Z,Y,X x87 operation order.
    unsigned words[3];
    const auto* nav = &probe.nav;
    const auto* heading = probe.heading;
    asm volatile(
        "movl 0xc4(%%esi), %%ecx\n\t"
        "flds 8(%%edi)\n\t"
        "movl 0xc0(%%esi), %%eax\n\t"
        "movl 0xbc(%%esi), %%edx\n\t"
        "movl %%ecx, %[z]\n\tfmuls %[z]\n\t"
        "flds 4(%%edi)\n\tmovl %%eax, %[y]\n\tfmuls %[y]\n\t"
        "movl %%edx, %[x]\n\tfaddp %%st, %%st(1)\n\t"
        "flds (%%edi)\n\tfmuls %[x]\n\tfaddp %%st, %%st(1)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax\n\t"
        "testb $5, %%ah\n\tjp 1f\n\tmovb $1, 0x7e8(%%ebx)\n\t1:"
        : [x] "=m"(words[0]), [y] "=m"(words[1]), [z] "=m"(words[2])
        : "b"(this), "S"(nav), "D"(heading)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)");
}
void AIVehicleHuman::RunWrongWayProbe(void* payload) {
    auto& probe = *static_cast<WrongWayProbe*>(payload);
    driver::TableOf<driver::DriverStateTable>(probe.state).heading(probe.state, probe.heading);
    auto& nav = probe.nav;
    nav.Initialize();
    probe.constructed = true;
    asm volatile("" : : : "memory");
    nav.navigationMode = 2;
    world::WRoadNav::SetPathPolicy(&nav, 4);
    nav.field_51 = Global<volatile unsigned char>(NFS_AT(bss_009B3829)) != 0 ? 1 : 0;
    nav.laneType = 0;
    nav.field_52 = 0;
    nav.field_54 = 0;
    InitializeWrongWayRoute(&nav, probe.state, probe.heading);
    if (nav.field_50 != 0) {
        const unsigned segment = ::nfs::world::VolatileRoadNetwork().segments +
                                 static_cast<unsigned>(nav.segmentIndex) * 0x16u;
        if (segment != 0 && (*reinterpret_cast<const unsigned short*>(segment + 0xa) & 0x8000u) != 0)
            probe.human->PublishWrongWay(probe);
    }
    probe.constructed = false;
    nav.Destroy();
}
void AIVehicleHuman::UpdateWrongWay() {
    void* const state = WrongWayState();
    if (state == nullptr) return;
    WrongWayProbe probe;
    probe.human = this;
    probe.state = state;
    probe.constructed = false;
    platform::RunWithRuntimeCleanup(RunWrongWayProbe, DestroyWrongWayProbe, &probe);
}
unsigned char AIVehicleHuman::IsDragSteering() {
    void* const vehicle = driver::VehicleAI(this);
    void* const first = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    if (driver::TableOf<driver::DriverStateTable>(first).raceMode(first) != 1) return 0;
    void* const fresh = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    const long double speed = driver::TableOf<driver::DriverStateTable>(fresh).speed(fresh);
    bool permitted;
    // Native40802C rejects ordered less; unordered continues.
    asm volatile("fcomps %[one]\n\tfnstsw %%ax\n\ttestb $5, %%ah"
                 : "=@ccp"(permitted)
                 : "t"(speed), [one] "m"(Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))
                 : "eax", "cc", "memory", "st");
    if (!permitted) return 0;
    void* const owner = base.base.base.base.field_34;
    void* const target = driver::TableOf<driver::DriverOwnerTable>(owner).target(owner);
    if (target != nullptr && driver::TableOf<driver::DriverTargetTable>(target).steeringLocked(target) != 0) return 0;
    return field_7e8 == 0 ? 1 : 0;
}
void AIVehicleHuman::ChangeDragLane(unsigned char left) {
    volatile unsigned word = left;
    ChangeDragLaneArgument(word);
}
void AIVehicleHuman::ChangeDragLaneArgument(volatile unsigned& leftWord) {
    if (IsDragSteering() == 0) return;
    void* const vehicle = driver::VehicleAI(this);
    auto* const nav = static_cast<world::WRoadNav*>(driver::TableOf<driver::VehicleTable>(vehicle).navigation(vehicle));
    if (nav == nullptr) return;
    // Native408085 borrows the incoming byte after both callbacks, then replaces
    // that same argument cell with the signed lane direction before dispatch.
    const unsigned char left = *reinterpret_cast<const volatile unsigned char*>(&leftWord);
    const int direction = left != 0 ? -1 : 1;
    leftWord = static_cast<unsigned>(direction);
    nav->ChangeDragLanes(direction);
}
void NFS_THISCALL UpdateWrongWay_407e10(void* self) { static_cast<AIVehicleHuman*>(self)->UpdateWrongWay(); }
unsigned char NFS_THISCALL IsDragSteering_407ff0(void* self) { return static_cast<AIVehicleHuman*>(self)->IsDragSteering(); }
struct HumanLaneEntry {
    __attribute__((noipa)) static void Run(AIVehicleHuman* human, volatile unsigned& left) {
        human->ChangeDragLaneArgument(left);
    }
};
__attribute__((naked)) void NFS_THISCALL ChangeDragLanes_408060(void*, unsigned char) {
    asm volatile("subl $0x7cc, %%ecx\n\tleal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\t"
                 "leal 8(%%esp), %%esp\n\tret $4" : : "i"(&HumanLaneEntry::Run));
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00407e10, nfs::ai::UpdateWrongWay_407e10);
NFS_DIAGNOSTIC_CODE(0x00407e10, nfs::ai::UpdateWrongWay_407e10);
NFS_BIND_CODE(0x00407ff0, nfs::ai::IsDragSteering_407ff0);
NFS_DIAGNOSTIC_CODE(0x00407ff0, nfs::ai::IsDragSteering_407ff0);
NFS_BIND_CODE(0x00408060, nfs::ai::ChangeDragLanes_408060);
NFS_DIAGNOSTIC_CODE(0x00408060, nfs::ai::ChangeDragLanes_408060);
