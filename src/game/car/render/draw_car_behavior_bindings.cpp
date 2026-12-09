#include "game/car/render/draw_car_behavior_bindings.h"
#include "game/car/render/draw_car_factories.h"
#include "game/car/render/draw_race_car_construction.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) BehaviorRegistry {
    unsigned char unk_00[4];
    void* volatile entries;
};
static_assert(offsetof(BehaviorRegistry, entries) == 4);

bool Matches(const DrawCarBehaviorMessage& message, unsigned guardAddress) {
    unsigned id = message.id;
    // Materialize the fresh id before reading the guard, as in the native tests.
    asm volatile("" : "+r"(id) : : "memory");
    const unsigned expected = *reinterpret_cast<const volatile DrawCarWord*>(guardAddress);
    return id == expected;
}

void* FindCurrentInterface(DrawCarRenderService& car, unsigned originalKey) {
    auto* const registry = static_cast<BehaviorRegistry*>(car.body);
    void* const entries = registry->entries;
    return stl::SortedFindValue8(entries, CodeAddress(originalKey));
}
}  // namespace

void DrawCarBehaviorBindings::BindWheelInterfaces(DrawCarRenderService& car) {
    car.wheels = FindCurrentInterface(car, 0x404040u);
    car.extra = FindCurrentInterface(car, 0x445650u);
}

void DrawCarBehaviorBindings::BindMotionInterface(DrawCarRenderService& car) {
    car.state = FindCurrentInterface(car, 0x4039e0u);
}

void DrawCarBehaviorBindings::BindEquipmentInterfaces(DrawCarRenderService& car) {
    car.engine = FindCurrentInterface(car, 0x405000u);
    car.lights = FindCurrentInterface(car, 0x620fd0u);
    car.sound = FindCurrentInterface(car, 0x68cc70u);
}

void DrawCarBehaviorBindings::BindPerformanceInterfaces(void* storage) {
    auto& performance = *static_cast<DrawPerformanceCarStorage*>(storage);
    performance.primaryBinding = FindCurrentInterface(performance.car, 0x404010u);
    performance.secondaryBinding = FindCurrentInterface(performance.car, 0x404020u);
}

void NFS_THISCALL DrawCarBehaviorBindings::RefreshCar(
    void* storage, const DrawCarBehaviorMessage* message) {
    // Native EDI holds this pointer across lookups, independently of its incoming cell.
    auto* heldMessage = message;
    asm volatile("" : "+r"(heldMessage) : : "memory");
    auto& car = *static_cast<DrawCarRenderService*>(storage);
    if (Matches(*heldMessage, NFS_AT(bss_0092C658))) {
        BindWheelInterfaces(car);
    }
    if (Matches(*heldMessage, NFS_AT(bss_0092C5E0))) {
        BindMotionInterface(car);
    }
    if (Matches(*heldMessage, NFS_AT(bss_0092C618))) {
        BindEquipmentInterfaces(car);
    }
}

void NFS_THISCALL DrawCarBehaviorBindings::RefreshPerformance(
    void* storage, const DrawCarBehaviorMessage* message) {
    // Retain the native entry pointer across callbacks independently of S+4.
    auto* heldMessage = message;
    asm volatile("" : "+r"(heldMessage) : : "memory");
    if (Matches(*heldMessage, NFS_AT(bss_0092C5A0))) {
        BindPerformanceInterfaces(storage);
    }
    RefreshCar(storage, heldMessage);
}

void NFS_THISCALL DrawCarBehaviorBindings::RefreshRace(
    void* storage, const DrawCarBehaviorMessage* message) {
    // Retain the native entry pointer across callbacks independently of S+4.
    auto* heldMessage = message;
    asm volatile("" : "+r"(heldMessage) : : "memory");
    auto& race = *static_cast<DrawRaceCarStorage*>(storage);
    if (Matches(*heldMessage, NFS_AT(bss_0092C5A0))) {
        race.raceSource = FindCurrentInterface(race.car, 0x604250u);
        // Native rechecks both words after this lookup; it is not an else-if.
        if (Matches(*heldMessage, NFS_AT(bss_0092C5A0))) {
            BindPerformanceInterfaces(storage);
        }
    }
    RefreshCar(storage, heldMessage);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a3c70, nfs::car::DrawCarBehaviorBindings::RefreshCar);
NFS_DIAGNOSTIC_CODE(0x006a3c70, nfs::car::DrawCarBehaviorBindings::RefreshCar);
NFS_BIND_CODE(0x006a3d20, nfs::car::DrawCarBehaviorBindings::RefreshPerformance);
NFS_DIAGNOSTIC_CODE(0x006a3d20, nfs::car::DrawCarBehaviorBindings::RefreshPerformance);
NFS_BIND_CODE(0x006a3d70, nfs::car::DrawCarBehaviorBindings::RefreshRace);
NFS_DIAGNOSTIC_CODE(0x006a3d70, nfs::car::DrawCarBehaviorBindings::RefreshRace);
