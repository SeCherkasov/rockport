#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/math/transforms/transform.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/world/roads/wroadnav.h"
#include "platform/runtime_cleanup.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { long double UMath_Normalize(float*); }
namespace nfs::ai {
namespace {
constexpr float initialHelicopterHeight = 20.0f;

template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using Place = void NFS_THISCALL(void*, const void*, const float*);
struct HelicopterMoverTable { void* unk_0[38]; Place* place; };
static_assert(offsetof(HelicopterMoverTable, place) == 0x98);
}
struct AICopManager::HelicopterPlacement {
    AICopManager* manager;
    void* pursuit;
    void* helicopter;
    cop::SubjectView* target;
    unsigned point[3];
    unsigned direction[3];
    unsigned place[3];
    unsigned facing[3];
    world::WRoadNav navigator;
    volatile bool constructed;
};

void AICopManager::ChooseHelicopterPosition(HelicopterPlacement& flight) {
    auto& nav = flight.navigator;
    world::WRoadNav::SetPathPolicy(&nav, 0);
    nav.navigationMode = 2;
    world::WRoadNav::InitializeAtPoint(&nav, reinterpret_cast<unsigned>(flight.point),
        reinterpret_cast<unsigned>(flight.direction), 0, 0);
    if (nav.field_50 != 0) {
        nav.Advance(0x437a0000u, reinterpret_cast<const float*>(flight.direction), 0);
        CopyWords(flight.place, nav.position, 3);
        CopyWords(flight.facing, &nav.field_bc, 3);
        // Normalize returns an x87 value; native426B1C drops it.
        math::UMath_Normalize(reinterpret_cast<float*>(flight.facing));
    } else {
        CopyWords(flight.place, flight.target->position, 3);
        CopyWords(flight.facing, flight.target->direction, 3);
    }
}

void AICopManager::PlaceHelicopter(HelicopterPlacement& flight) {
    void* const heli = flight.helicopter;
    // Native426B4B keeps height arithmetic and the reset call in this order.
    asm volatile("flds %[height]\n\t"
                 "movl (%[heli]), %%edx\n\t"
                 "fadds %[heightBias]\n\t"
                 "movl %[heli], %%ecx\n\t"
                 "fstps %[height]\n\t"
                 "call *128(%%edx)"
                 : [height] "+m"(flight.place[1])
                 : [heli] "r"(heli), [heightBias] "m"(initialHelicopterHeight)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    unsigned built[16];
    void* const made = math::Matrix4::BuildDirectionFrame(built, flight.facing, nullptr);
    const auto& vehicleTable = cop::TableOf<cop::VehicleTable>(heli);
    asm volatile("" : : "r"(&vehicleTable) : "memory");
    unsigned matrix[16];
    CopyWords(matrix, made, 16);
    void* const rider = vehicleTable.owner(heli);
    void* const mover = cop::TableOf<cop::ObjectTable>(rider).body(rider);
    cop::TableOf<HelicopterMoverTable>(mover).place(
        mover, matrix, reinterpret_cast<const float*>(flight.place));
    void* const brain = cop::TableOf<cop::VehicleTable>(heli).ai(heli);
    cop::TableOf<cop::VehicleAITable>(brain).activate(brain);
    cop::TableOf<cop::PursuitTable>(flight.pursuit).attach(flight.pursuit, heli);
    activeHelicopters = static_cast<unsigned>(activeHelicopters) + 1u;
}

void AICopManager::RunHelicopterPlacement(void* payload) {
    auto& flight = *static_cast<HelicopterPlacement*>(payload);
    flight.navigator.Initialize();
    flight.constructed = true;
    flight.manager->ChooseHelicopterPosition(flight);
    flight.manager->PlaceHelicopter(flight);
}
void AICopManager::UnwindHelicopterPlacement(void* payload) {
    auto& flight = *static_cast<HelicopterPlacement*>(payload);
    if (flight.constructed) {
        // Native state -1 precedes Destroy; this function has one EH stage.
        flight.constructed = false;
        flight.navigator.Destroy();
    }
}

unsigned char AICopManager::SpawnPursuitHelicopterArgument(void* const volatile& pursuit) {
    if (AIVehicleHelicopter::HasActiveVehicle() != 0) return 0;
    void* const heli = AcquireVehicle(this, ::nfs::car::HelicopterVehicleKind(), 0);
    if (heli == nullptr) return 0;
    // The incoming word is first read only after AcquireVehicle returns.
    void* const activity = pursuit;
    auto* const target = static_cast<cop::SubjectView*>(
        cop::TableOf<cop::PursuitSubjectTable>(activity).subject(activity));
    if (target == nullptr) return 0;
    HelicopterPlacement flight;
    flight.manager = this;
    flight.pursuit = activity;
    flight.helicopter = heli;
    flight.target = target;
    flight.constructed = false;
    CopyWords(flight.point, target->position, 3);
    // Keep the three DWORD rounding points and native interleaved reads.
    asm volatile("movl 32(%[target]), %%eax\n\t"
                 "movl %%eax, 0(%[direction])\n\t"
                 "flds 0(%[direction])\n\t"
                 "fmuls " NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "\n\t"
                 "movl 36(%[target]), %%ecx\n\t"
                 "movl 40(%[target]), %%edx\n\t"
                 "fstps 0(%[direction])\n\t"
                 "movl %%ecx, 4(%[direction])\n\t"
                 "flds 4(%[direction])\n\t"
                 "movl %%edx, 8(%[direction])\n\t"
                 "fmuls " NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "\n\t"
                 "fstps 4(%[direction])\n\t"
                 "flds 8(%[direction])\n\t"
                 "fmuls " NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "\n\t"
                 "fstps 8(%[direction])"
                 : "+m"(flight.direction)
                 : [target] "r"(target), [direction] "r"(flight.direction)
                 : "eax", "ecx", "edx", "st", "memory");
    platform::RunWithRuntimeCleanup(RunHelicopterPlacement,
                                     UnwindHelicopterPlacement, &flight);
    return 1;
}
unsigned char AICopManager::SpawnPursuitHelicopter(void* pursuit) {
    return SpawnPursuitHelicopterArgument(pursuit);
}
}  // namespace nfs::ai
