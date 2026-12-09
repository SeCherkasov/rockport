#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/world/roads/wroadnav.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
unsigned RawWord(const void* source, unsigned offset) {
    unsigned result;
    __builtin_memcpy(&result, static_cast<const unsigned char*>(source) + offset, 4);
    return result;
}
void ReverseSpawnHeading(float* heading) {
    asm volatile("flds 0(%[heading])\n\tfmuls %[flip]\n\tfstps 0(%[heading])\n\t"
                 "flds 4(%[heading])\n\tfmuls %[flip]\n\tfstps 4(%[heading])\n\t"
                 "flds 8(%[heading])\n\tfmuls %[flip]\n\tfstps 8(%[heading])"
                 : : [heading] "r"(heading), [flip] "m"(NFS_OBJ(earlySharedFloatNegativeOne))
                 : "st", "memory");
}
}
struct AICopManager::SpawnPosition {
    AICopManager* manager;
    cop::SpawnPositionArguments* arguments;
    cop::SubjectView* body;
    float* heading;
    world::WRoadNav nav;
    bool constructed;
    unsigned char result;
};

bool AICopManager::SeatSpawnNavigator(SpawnPosition& position) {
    auto& nav = position.nav;
    void* const owner = position.body->vehicle;
    if (owner != nullptr) {
        void* const permission = stl::SortedFindValue8(cop::Registry(owner), CodeAddress(0x004037e0u));
        if (permission != nullptr) {
            if (cop::TableOf<cop::SpawnPermissionTable>(permission).permitted(permission) != 0) {
                nav.field_51 = Global<unsigned char>(NFS_AT(bss_009B3829)) != 0 ? 1 : 0;
            } else {
                nav.field_51 = 0;
                nav.field_52 = 0;
                nav.field_53 = 1;
            }
        }
    }
    world::WRoadNav::SetPathPolicy(&nav, 0);
    nav.navigationMode = 2;
    const void* const origin = position.body->position;
    world::WRoadNav::InitializeAtPoint(&nav, reinterpret_cast<unsigned>(origin),
        reinterpret_cast<unsigned>(position.heading), 0, 0);
    if (nav.field_50 != 0) return true;
    if (nav.field_53 == 0) return false;
    nav.field_53 = 0;
    world::WRoadNav::InitializeAtPoint(&nav, reinterpret_cast<unsigned>(origin),
        reinterpret_cast<unsigned>(position.heading), 0, 0);
    return nav.field_50 != 0;
}

bool AICopManager::CheckSpawnPosition(SpawnPosition& position) {
    auto& nav = position.nav;
    auto& arguments = *position.arguments;
    // 41f024 reads the physical distance cell after Init callbacks.
    nav.Advance(arguments.distance, position.heading, 0);
    float* const spot = arguments.spot;
    StoreWord(spot, 0, RawWord(nav.position, 0));
    StoreWord(spot, 4, RawWord(nav.position, 4));
    StoreWord(spot, 8, RawWord(nav.position, 8));
    StoreWord(position.heading, 0, RawWord(&nav.field_bc, 0));
    StoreWord(position.heading, 4, RawWord(&nav.field_bc, 4));
    StoreWord(position.heading, 8, RawWord(&nav.field_bc, 8));
    auto* const world = reinterpret_cast<unsigned char*>(::nfs::attrib::GameplayManager::Current());
    const unsigned char bounded = world[0x2b4] == 0 && world[0x111] == 0 ? 1 : 0;
    // Native41f09c initializes only the low byte, then pushes the full word.
    volatile unsigned boundedWord;
    asm volatile("" : "=m"(boundedWord));
    *reinterpret_cast<volatile unsigned char*>(&boundedWord) = bounded;
    using Check = unsigned char NFS_THISCALL(void*, float*, unsigned, int, int, unsigned);
    if (CodeAt<Check>(0x00419fc0u)(&field_48, spot, 0, 0, 0, boundedWord) == 0)
        return false;
    if (bounded == 0) ReverseSpawnHeading(position.heading);
    return true;
}

void AICopManager::RunSpawnPosition(void* payload) {
    auto& position = *static_cast<SpawnPosition*>(payload);
    position.nav.Initialize();
    position.constructed = true;
    if (position.manager->SeatSpawnNavigator(position))
        position.result = position.manager->CheckSpawnPosition(position) ? 1 : 0;
}

void AICopManager::UnwindSpawnPosition(void* payload) {
    auto& position = *static_cast<SpawnPosition*>(payload);
    if (position.constructed) {
        // Native state0 -> -1 before 76e220; no remaining cleanup stage.
        position.constructed = false;
        position.nav.Destroy();
    }
}

unsigned char AICopManager::FindPursuitSpawnPositionArgument(cop::SpawnPositionArguments& arguments) {
    void* const target = arguments.target;
    auto* const body = static_cast<cop::SubjectView*>(
        cop::TableOf<cop::PursuitSubjectTable>(target).subject(target));
    if (body == nullptr) return 0;
    float* const heading = arguments.heading;
    const void* const source = body->direction;
    // Keep the comparison before raw direction stores; outputs may alias the
    // borrowed distance cell. The second FLD follows all three stores.
    asm volatile(
        "flds %[distance]\n\t"
        "fcomps %[zero]\n\t"
        "movl 0(%[source]), %%eax\n\t"
        "movl %%eax, 0(%[heading])\n\t"
        "movl 4(%[source]), %%eax\n\t"
        "movl %%eax, 4(%[heading])\n\t"
        "fnstsw %%ax\n\t"
        "movl 8(%[source]), %%ecx\n\t"
        "testb $5, %%ah\n\t"
        "movl %%ecx, 8(%[heading])\n\t"
        "jp 1f\n\t"
        "flds 0(%[heading])\n\t"
        "fmuls %[minus_one]\n\t"
        "fstps 0(%[heading])\n\t"
        "flds 4(%[heading])\n\t"
        "fmuls %[minus_one]\n\t"
        "fstps 4(%[heading])\n\t"
        "flds 8(%[heading])\n\t"
        "fmuls %[minus_one]\n\t"
        "fstps 8(%[heading])\n\t"
        "flds %[distance]\n\t"
        "fmuls %[minus_one]\n\t"
        "fstps %[distance]\n\t"
        "1:"
        : [distance] "+m"(arguments.distance), "+m"(heading[0]),
          "+m"(heading[1]), "+m"(heading[2])
        : [source] "r"(source), [heading] "r"(heading),
          [zero] "m"(NFS_OBJ(sharedFloatZero)),
          [minus_one] "m"(NFS_OBJ(earlySharedFloatNegativeOne))
        : "eax", "ecx", "st", "cc", "memory");

    SpawnPosition position;
    position.manager = this;
    position.arguments = &arguments;
    position.body = body;
    position.heading = heading;
    position.constructed = false;
    position.result = 0;
    platform::RunWithRuntimeCleanup(RunSpawnPosition, UnwindSpawnPosition, &position);
    return position.result;
}

unsigned char AICopManager::FindPursuitSpawnPosition(
    void* target, float* spot, float* heading, unsigned distanceWord) {
    cop::SpawnPositionArguments arguments{target, spot, heading, distanceWord};
    return FindPursuitSpawnPositionArgument(arguments);
}
}  // namespace nfs::ai
