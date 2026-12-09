#include "game/ai/ai_asset_names.h"
#include "game/ai/pursuit/cop_manager_spawn.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/ai/pursuit/cop_manager_queued_deployment.h"
#include "game/ai/pursuit/cop_manager_vehicle_placement.h"
#include "core/hash.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/ai/pursuit/pursuit_support_settings.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
unsigned char NFS_THISCALL FindSpawnAhead_41eed0(void*, void*, float*, float*, unsigned);
unsigned char NFS_THISCALL SpawnHelicopter_4269a0(void*, void*);
namespace {
constexpr float spawnReachMargin = 60.0f;

template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
unsigned WithLowByte(unsigned reply, unsigned byte) {
    return (reply & 0xffffff00u) | byte;
}

// Both pool calls allocate their two real argument words before reading the
// current selection. Overwrite that same first word, not a copied request.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* TakeSpawnVehicle(AICopManager* manager, unsigned filtered) {
    AICopManager* held = manager;
    void* result;
    const volatile unsigned frameAnchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tpush %[filter]\n\tpush %%esi\n\t"
                 "movl %[wanted],%%ecx\n\tmov %%ecx,(%%esp)\n\t"
                 "mov %%esi,%%ecx\n\tcall %P[entry]"
       : "=&a"(result), "+S"(held)
       : [anchor] "m"(frameAnchor), [filter] "m"(filtered),
         [wanted] "m"(Global<const volatile unsigned>(NFS_AT(bss_0092C52C))),
         [entry] "i"(&AICopManager::AcquireVehicle)
       : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
         "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

// Keep the first physical cdecl word (which HashString may replace with
// length) pending across the second hash. Native performs one common ADD8.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool IsHelicopterName(const char* name) {
    unsigned requested, helicopter;
    const volatile unsigned frameAnchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tpush %%edi\n\tcall " NFS_ASM_CODE(6079040) "\n\t"
                 "mov %%eax,%%ebx\n\tpush %[helicopter]\n\tcall " NFS_ASM_CODE(6079040) "\n\t"
                 "add $8,%%esp"
       : "=&b"(requested), "=&a"(helicopter)
       : "D"(name), [anchor] "m"(frameAnchor),
         [helicopter] "i"(NFS_AT(copHelicopterName))
       : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
         "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return requested == helicopter;
}

// These calls retain the accepted provider's entire EAX, including the
// upper bytes that its C++ byte/bool return type does not describe.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned SpawnHelicopterRaw(AICopManager* manager, void* pursuit) {
    AICopManager* held = manager;
    unsigned result;
    const volatile unsigned frameAnchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tpush %[pursuit]\n\tmov %%esi,%%ecx\n\t"
                 "call %P[entry]"
       : "=&a"(result), "+S"(held)
       : [anchor] "m"(frameAnchor), [pursuit] "m"(pursuit),
         [entry] "i"(&SpawnHelicopter_4269a0)
       : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
         "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned PlaceNamedVehicleRaw(AICopManager* manager, void* pursuit, void* vehicle) {
    AICopManager* held = manager;
    unsigned result;
    const volatile unsigned frameAnchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tpush %[vehicle]\n\tpush %[pursuit]\n\t"
                 "mov %%esi,%%ecx\n\tcall %P[entry]"
       : "=&a"(result), "+S"(held)
       : [anchor] "m"(frameAnchor), [vehicle] "m"(vehicle),
         [pursuit] "m"(pursuit), [entry] "i"(&PlaceInPursuit_430e60)
       : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
         "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned SpawnBehindRaw(AICopManager* manager, void* subject, void* vehicle) {
    AICopManager* held = manager;
    unsigned result;
    const volatile unsigned frameAnchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tpush %[vehicle]\n\tpush %[subject]\n\t"
                 "mov %%esi,%%ecx\n\tcall %P[entry]"
       : "=&a"(result), "+S"(held)
       : [anchor] "m"(frameAnchor), [vehicle] "m"(vehicle),
         [subject] "m"(subject), [entry] "i"(&SpawnBehind_426850)
       : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
         "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned SpawnNowRaw(AICopManager* manager, void* pursuit) {
    AICopManager* held = manager;
    unsigned result;
    const volatile unsigned frameAnchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tpush %[pursuit]\n\tmov %%esi,%%ecx\n\t"
                 "call %P[entry]"
       : "=&a"(result), "+S"(held)
       : [anchor] "m"(frameAnchor), [pursuit] "m"(pursuit),
         [entry] "i"(&AICopManager_SpawnCopCarNow)
       : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
         "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

// Load both pointer arguments into fixed registers before changing ESP.
// 42EB35..45 and 42EB6A..70 pass distinct point/heading words to slot 5C.
__attribute__((noipa))
void PlaceVehiclePoint(void* body, const float* point, const float* direction) {
    void* held = body;
    asm volatile("mov (%%esi),%%eax\n\t"
                 "push %%edi\n\tpush %%ebx\n\t"
                 "mov %%esi,%%ecx\n\tcall *0x5c(%%eax)"
       : "+S"(held)
       : "b"(point), "D"(direction)
       : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
         "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
// Capture the body's registry before preparing its one-word lookup packet.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* FindSpawnListener(void* body) {
    void* held = body;
    void* result;
    const unsigned key = CodeAddress(0x004038e0u);
    const volatile unsigned frameAnchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tmov 4(%%esi),%%ecx\n\t"
                 "push %[key]\n\tcall %P[entry]"
       : "=&a"(result), "+S"(held)
       : [anchor] "m"(frameAnchor), [key] "m"(key),
         [entry] "i"(&stl::SortedFindValue8)
       : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
         "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned AttachSpawnedVehicle(void* pursuit, void* vehicle) {
    void* held = pursuit;
    unsigned result;
    const volatile unsigned frameAnchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tmov (%%esi),%%eax\n\t"
                 "push %[vehicle]\n\tmov %%esi,%%ecx\n\tcall *0x78(%%eax)"
       : "=&a"(result), "+S"(held)
       : [anchor] "m"(frameAnchor), [vehicle] "m"(vehicle)
       : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
         "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
}

struct AICopManager::VehicleSpawn {
    void* vehicle;
    unsigned reachWord;
    void* pursuit;
    float direction[3];
    float point[3];
};

void AICopManager::ReadPursuitSpawnReach(VehicleSpawn& spawn) {
    auto* const game = static_cast<cop::SpawnGameState*>(
        static_cast<void*>(::nfs::attrib::GameplayManager::Current()));
    if (game->racing != 0 || game->unk_111 != 0) {
        spawn.reachWord = 0x42a00000u;
        return;
    }
    // The difference is rounded to the same four-byte word before reclaim.
    asm volatile("flds %[farthest]\n\tfsubs %[extra]\n\tfstps %[reach]"
       : [reach] "=m"(spawn.reachWord)
       : [farthest] "m"(static_cast<const volatile float&>(cop::SupportSettings().maximumSpawnReach)),
         [extra] "m"(spawnReachMargin)
       : "st", "memory");
}

bool AICopManager::AcquirePursuitVehicle(VehicleSpawn& spawn) {
    spawn.vehicle = TakeSpawnVehicle(this, 1u);
    // The native game-state reads and F32 rounding precede even the fallback.
    ReadPursuitSpawnReach(spawn);
    if (spawn.vehicle == nullptr) {
        const unsigned wanted = Global<const volatile unsigned>(NFS_AT(bss_0092C52C));
        spawn.vehicle = UnspawnFurthestCop(wanted);
    }
    return spawn.vehicle != nullptr;
}

unsigned AICopManager::PlacePursuitVehicle(VehicleSpawn& spawn) {
    void* const unit = spawn.vehicle;
    cop::TableOf<cop::VehicleTable>(unit).reset(unit);
    void* const body = cop::TableOf<cop::VehicleTable>(unit).ai(unit);
    PlaceVehiclePoint(body, spawn.point, spawn.direction);
    cop::TableOf<cop::VehicleAITable>(body).activate(body);
    void* const listener = FindSpawnListener(body);
    if (listener != nullptr) {
        cop::TableOf<cop::PursuitAITable>(listener).spawned(listener);
    }
    const unsigned reply = AttachSpawnedVehicle(spawn.pursuit, unit);
    // INC wraps the physical DWORD; signed C++ overflow is not its contract.
    auto& count = *reinterpret_cast<volatile unsigned*>(&activeCars);
    count = count + 1u;
    return WithLowByte(reply, 1u);
}

unsigned AICopManager::RecoverPursuitSpawn(VehicleSpawn& spawn) {
    if (cop::TableOf<cop::PursuitTable>(spawn.pursuit).target(spawn.pursuit) == nullptr) {
        return 0;
    }
    // This route still reports failure even when the behind-target attempt
    // succeeds. Preserve that attempt's upper EAX while clearing only AL.
    return WithLowByte(SpawnNowRaw(this, spawn.pursuit), 0u);
}

unsigned AICopManager::SpawnPursuitVehicleArgument(void* const volatile& argument) {
    VehicleSpawn spawn;
    if (!AcquirePursuitVehicle(spawn)) return 0;
    // 42EB06 is the first incoming-cell read; retain this value thereafter.
    spawn.pursuit = argument;
    if (FindSpawnAhead_41eed0(this, spawn.pursuit, spawn.point,
                            spawn.direction, spawn.reachWord) == 0) {
        return RecoverPursuitSpawn(spawn);
    }
    return PlacePursuitVehicle(spawn);
}
unsigned char AICopManager::SpawnPursuitVehicle(void* pursuit) {
    return static_cast<unsigned char>(SpawnPursuitVehicleArgument(pursuit));
}

unsigned AICopManager::SpawnCopCarNowArgument(void* const volatile& subject) {
    void* const vehicle = TakeSpawnVehicle(this, 0u);
    if (vehicle == nullptr) return 0;
    // The pool callback may change the original caller cell.
    void* const target = subject;
    return WithLowByte(SpawnBehindRaw(this, target, vehicle), 1u);
}
unsigned char AICopManager::SpawnCopCarNow(void* subject) {
    return static_cast<unsigned char>(SpawnCopCarNowArgument(subject));
}

unsigned AICopManager::SpawnVehicleByNameArgument(cop::NamedSpawnArguments& arguments) {
    const char* const name = arguments.name;
    if (IsHelicopterName(name)) {
        return SpawnHelicopterRaw(this, arguments.pursuit);
    }
    // Keep the captured name; only pursuit is re-read after this callback.
    void* const vehicle = FindAvailableVehicle(name);
    if (vehicle == nullptr) return 0;
    return PlaceNamedVehicleRaw(this, arguments.pursuit, vehicle);
}
bool AICopManager::SpawnVehicleByName(void* pursuit, const char* name) {
    cop::NamedSpawnArguments arguments{pursuit, name};
    return static_cast<unsigned char>(SpawnVehicleByNameArgument(arguments)) != 0;
}
}  // namespace nfs::ai
