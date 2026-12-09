#include "game/sim/interface_index_storage.h"
#include "game/audio/original_data/low_rdata.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "core/hash.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::math { long double UMath_Normalize(float*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct PriorityViewTable { void* unk_0[1]; cop::Object* view; };
struct PriorityCameraTable {
    void* unk_0[21]; cop::Object* facing; void* unk_58[2]; cop::Object* position;
};
struct PriorityKeeperTable { void* unk_0; cop::UpdateFlag* keep; };
static_assert(offsetof(PriorityCameraTable, facing) == 0x54);
static_assert(offsetof(PriorityCameraTable, position) == 0x60);
static_assert(offsetof(PriorityKeeperTable, keep) == 4);
void* CurrentPriorityView() {
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0) return Opaque<void*>(nullptr);
    return *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
}
}

struct AICopManager::CopPriority {
    volatile unsigned* wanted;
    union { unsigned origin[3]; unsigned message[6]; };
    float facing[3];
    float towards[3];
    float dot;
    float best;
    unsigned chosenIndex;

    volatile unsigned char& Chosen() { return *reinterpret_cast<volatile unsigned char*>(wanted); }
};

void AICopManager::ReadPriorityView(CopPriority& priority) {
    void* view = CurrentPriorityView();
    void* camera = cop::TableOf<PriorityViewTable>(view).view(view);
    const void* const origin = cop::TableOf<PriorityCameraTable>(camera).position(camera);
    CopyWords(priority.origin, origin, 3);
    view = CurrentPriorityView();
    camera = cop::TableOf<PriorityViewTable>(view).view(view);
    void* const direction = cop::TableOf<PriorityCameraTable>(camera).facing(camera);
    cop::TableOf<cop::SteeringTable>(direction).fillDirection(direction, priority.facing);
}

void AICopManager::ChooseCopToRelease(CopPriority& priority) {
    priority.best = 0;
    // Native426DE7 reuses the incoming wanted word's low byte.
    priority.Chosen() = 0;
    priority.chosenIndex = 0;
    unsigned index = 0;
    for (void** unit = field_c8; unit != RestartCacheEnd(); ++unit, ++index) {
        void* const vehicle = *unit;
        if (cop::TableOf<cop::RetiringVehicleTable>(vehicle).active(vehicle) == 0) continue;
        const float* const point = cop::TableOf<cop::VehicleTable>(vehicle).position(vehicle);
        const float* const origin = reinterpret_cast<const float*>(priority.origin);
        // Each difference is rounded to DWORD before Normalize410220.
        asm volatile("flds 0(%[point])\n\tfsubs 0(%[origin])\n\tfstps 0(%[towards])\n\t"
                     "flds 4(%[point])\n\tfsubs 4(%[origin])\n\tfstps 4(%[towards])\n\t"
                     "flds 8(%[point])\n\tfsubs 8(%[origin])\n\tfstps 8(%[towards])"
                     : "+m"(priority.towards)
                     : [point] "r"(point), [origin] "r"(origin),
                       [towards] "r"(priority.towards)
                     : "st", "memory");
        math::UMath_Normalize(priority.towards);
        // Native426E41..65: z + y + x, one final DWORD rounding before lookup.
        asm volatile("flds 8(%[facing])\n\tfmuls 8(%[towards])\n\t"
                     "flds 4(%[facing])\n\tfmuls 4(%[towards])\n\tfaddp\n\t"
                     "flds 0(%[towards])\n\tfmuls 0(%[facing])\n\tfaddp\n\t"
                     "fstps %[dot]"
                     : [dot] "=m"(priority.dot)
                     : [facing] "r"(priority.facing), [towards] "r"(priority.towards)
                     : "st", "st(1)", "memory");
        void* const keeper = stl::SortedFindValue8(cop::Registry(vehicle),
                                                  CodeAddress(0x00404ff0u));
        const bool kept = keeper != nullptr && cop::TableOf<PriorityKeeperTable>(keeper).keep(keeper) != 0;
        long double score = priority.dot;
        if (kept) score += Global<float>(NFS_AT(sharedUnitAndBaseInterface));
        asm volatile("" : "+t"(score) : : "memory");
        if (priority.Chosen() != 0 && !(score < priority.best)) continue;
        priority.best = static_cast<float>(score);
        priority.Chosen() = 1;
        priority.chosenIndex = index;
    }
}

void* AICopManager::FindPriorityCop(CopPriority& priority) {
    unsigned index = 0;
    for (void** unit = field_c8; unit != RestartCacheEnd(); ++unit, ++index) {
        void* const vehicle = *unit;
        if (cop::TableOf<cop::RetiringVehicleTable>(vehicle).active(vehicle) != 0 &&
            priority.chosenIndex == index) return vehicle;
    }
    return nullptr;
}

void AICopManager::RetirePriorityCop(CopPriority& priority, void* vehicle) {
    auto brain = [vehicle] { return cop::TableOf<cop::VehicleTable>(vehicle).ai(vehicle); };
    void* ai = brain();
    void* const primary = cop::TableOf<cop::VehicleAITable>(ai).target(ai);
    if (primary != nullptr) {
        cop::TableOf<cop::PursuitTable>(primary).detach(primary, vehicle);
    } else {
        ai = brain();
        if (cop::TableOf<cop::VehicleAITable>(ai).pursuit(ai) != nullptr) {
            ai = brain();
            void* const pursuit = cop::TableOf<cop::VehicleAITable>(ai).pursuit(ai);
            cop::TableOf<cop::PursuitTable>(pursuit).remove(pursuit, vehicle);
        }
    }
    ai = brain();
    cop::TableOf<cop::VehicleAITable>(ai).reset(ai);
    void* const owner = cop::TableOf<cop::VehicleTable>(vehicle).owner(vehicle);
    const unsigned name = ::nfs::HashString_5cc240(
        reinterpret_cast<const char*>(NFS_AT(soundAIFactoryName)));
    void* message;
    // Native slot34 leaves this pending cell for Make405680 RET8.
    asm volatile("movl (%[owner]), %%edx\n\tpushl $1\n\t"
                 "movl %[owner], %%ecx\n\tcall *52(%%edx)\n\t"
                 "pushl %%eax\n\tmovl %[storage], %%ecx\n\t"
                 "call " NFS_ASM_CODE(4216448)
                 : "=&a"(message), "+m"(priority.message)
                 : [owner] "r"(owner), [storage] "r"(priority.message)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    static_cast<unsigned*>(message)[1] = name;
    frontend::Hermes_Message_Deliver(message);
    const unsigned* const kind = cop::TableOf<cop::VehicleTable>(vehicle).key(vehicle);
    int& count = *kind == ::nfs::car::HelicopterVehicleKind() ? activeHelicopters : activeCars;
    count = static_cast<unsigned>(count) - 1u;
}

void AICopManager::UpdateCopPrioritiesArgument(volatile unsigned& wanted) {
    if (static_cast<int>(wanted) <= field_8c) return;
    CopPriority priority;
    priority.wanted = &wanted;
    ReadPriorityView(priority);
    ChooseCopToRelease(priority);
    void* const vehicle = FindPriorityCop(priority);
    if (vehicle != nullptr) RetirePriorityCop(priority, vehicle);
}
void AICopManager::UpdateCopPriorities(unsigned wanted) { UpdateCopPrioritiesArgument(wanted); }

struct CopPriorityEntry {
    __attribute__((noipa)) static void Update(AICopManager* manager, volatile unsigned& wanted) {
        manager->UpdateCopPrioritiesArgument(wanted);
    }
};
__attribute__((naked)) void NFS_THISCALL AICopManager_UpdateCopPriorities(
    [[maybe_unused]] void* self, [[maybe_unused]] int wanted) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 : : "i"(&CopPriorityEntry::Update));
    __builtin_unreachable();
}
}
NFS_BIND_CODE(0x00426d50, nfs::ai::AICopManager_UpdateCopPriorities);
NFS_DIAGNOSTIC_CODE(0x00426d50, nfs::ai::AICopManager_UpdateCopPriorities);
