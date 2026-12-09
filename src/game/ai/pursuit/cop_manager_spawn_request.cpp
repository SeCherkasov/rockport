#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/world/roads/wroadnav.h"
#include "core/fill.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// 0x410f90 receives the point in EBX and one float on the caller's stack.
// Keep that one nonstandard boundary out of the request policy.
bool Obstructed(float* point, float radius) {
    unsigned bits;
    __builtin_memcpy(&bits, &radius, sizeof bits);
    unsigned answer;
    asm volatile("pushl %[radius]\n\t"
                 "call *%[entry]\n\t"
                 "addl $4, %%esp"
                 : "=a"(answer)
                 : "b"(point), [radius] "r"(bits),
                   [entry] "r"(CodeAddress(0x00410f90u))
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return static_cast<unsigned char>(answer) != 0;
}
float Raised(float height) {
    volatile float result = static_cast<long double>(height) +
        NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    return result;
}
}

// One request keeps its raw vector snapshots through placement, road recovery,
// and role assignment. The request itself remains borrowed and is read again
// only when the activation callbacks have completed.
struct AICopManager::SpawnRequestPlacement {
    explicit SpawnRequestPlacement(cop::SpawnRequest& source) : request(source) {}

    cop::SpawnRequest& request;
    float position[3];
    float direction[3];
    void* vehicle;
    void* pursuitAI;
    void* ai;

    // Constructed only for the failed direct placement. The navigator is
    // initialized before the native state-zero cleanup scope begins.
    struct RoadRecovery {
        world::WRoadNav nav;
        float* position;
        float* direction;
        void* ai;
    };
};

bool AICopManager::AcquireSpawnRequestVehicle(SpawnRequestPlacement& placement) {
    CopyWords(placement.position, placement.request.at, 3);
    CopyWords(placement.direction, placement.request.toward, 3);
    UpdateCopPriorities(static_cast<unsigned>(activeCars) + 1u);
    void* const vehicle = FindAvailableVehicle(placement.request.name);
    if (vehicle == nullptr) return false;
    placement.vehicle = vehicle;
    using Find = void* NFS_THISCALL(void*, unsigned);
    void* const pursuitAI = Named<Find>(&stl::SortedFindValue8)(
        cop::Registry(vehicle), CodeAddress(0x004038e0u));
    if (pursuitAI == nullptr) return false;
    placement.pursuitAI = pursuitAI;
    void* const owner = cop::TableOf<cop::VehicleTable>(vehicle).owner(vehicle);
    if (owner == nullptr) return false;
    if (cop::TableOf<cop::ObjectTable>(owner).body(owner) == nullptr) return false;
    // The native code asks for the body twice; callbacks can change it.
    void* const body = cop::TableOf<cop::ObjectTable>(owner).body(owner);
    volatile float radius = cop::TableOf<cop::PhysicsTable>(body).radius(body);
    return !Obstructed(placement.position, radius);
}

void AICopManager::PlaceSpawnRequestVehicle(SpawnRequestPlacement& placement) {
    void* const vehicle = placement.vehicle;
    placement.position[1] = Raised(placement.position[1]);
    const bool placed = cop::TableOf<cop::VehicleTable>(vehicle).place(
        vehicle, placement.position, placement.direction);
    cop::TableOf<cop::VehicleTable>(vehicle).reset(vehicle);
    void* const ai = cop::TableOf<cop::VehicleTable>(vehicle).ai(vehicle);
    placement.ai = ai;
    cop::TableOf<cop::VehicleAITable>(ai).activate(ai);
    if (!placed) RecoverSpawnRequestVehicle(placement);
}

void AICopManager::RecoverSpawnRequestVehicle(SpawnRequestPlacement& placement) {
    SpawnRequestPlacement::RoadRecovery recovery;
    recovery.position = placement.position;
    recovery.direction = placement.direction;
    recovery.ai = placement.ai;
    recovery.nav.Initialize();
    // Native state zero covers InitAtPoint and the recovery callback,
    // and is cleared before Destroy (0x42e7fb..0x42e835).
    platform::RunWithRuntimeCleanup(RunSpawnRequestRecovery,
                                    ReleaseSpawnRequestRoad, &recovery);
}

void AICopManager::RunSpawnRequestRecovery(void* payload) {
    auto& recovery = *static_cast<SpawnRequestPlacement::RoadRecovery*>(payload);
    world::WRoadNav::InitializeAtPoint(&recovery.nav,
        reinterpret_cast<unsigned>(recovery.position),
        reinterpret_cast<unsigned>(recovery.direction), 0u, 0u);
    recovery.position[1] = Raised(recovery.nav.position[1]);
    cop::TableOf<cop::VehicleAITable>(recovery.ai).recover(recovery.ai);
}

void AICopManager::ReleaseSpawnRequestRoad(void* payload) {
    static_cast<SpawnRequestPlacement::RoadRecovery*>(payload)->nav.Destroy();
}

void AICopManager::AssignSpawnRequestRole(SpawnRequestPlacement& placement) {
    void* const vehicle = placement.vehicle;
    void* const pursuitAI = placement.pursuitAI;
    if (placement.request.pursue != 0) {
        using Player = void*(unsigned);
        void* const player = CodeAt<Player>(0x00425200u)(1u);
        void* const subject = cop::TableOf<cop::ObjectTable>(player).object(player);
        void* const pursuit = FindOrCreatePursuitActivity(subject);
        cop::TableOf<cop::PursuitAITable>(pursuitAI).setTarget(pursuitAI, 0u, subject);
        cop::TableOf<cop::PursuitTable>(pursuit).attach(pursuit, vehicle);
    } else if (placement.request.roadblock != 0) {
        cop::TableOf<cop::PursuitAITable>(pursuitAI).roadblock(pursuitAI);
    } else {
        cop::TableOf<cop::PursuitAITable>(pursuitAI).patrol(pursuitAI);
    }
}

bool AICopManager::TrySpawnRequest(void* value) {
    SpawnRequestPlacement placement(*static_cast<cop::SpawnRequest*>(value));
    if (!AcquireSpawnRequestVehicle(placement)) return false;
    PlaceSpawnRequestVehicle(placement);
    AssignSpawnRequestRole(placement);
    ++activeCars;
    return true;
}
}  // namespace nfs::ai
