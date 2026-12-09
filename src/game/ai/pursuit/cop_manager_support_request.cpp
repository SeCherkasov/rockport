#include "game/ai/ai_asset_names.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/ai/pursuit/pursuit_support_settings.h"
#include "game/array/wordvector.h"
#include "game/sim/random.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/hook.h"
#include "game/message/original_data/objects.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::message {
void* NFS_THISCALL MReqBackup_MReqBackup(void*, unsigned);
}
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }

namespace nfs::ai::cop::detail {
namespace {
constexpr const char* kPursuitGoal = copy::rdata_0089092C.field_00;
constexpr const char* kHeadOnRamGoal = copy::rdata_0089091C;
constexpr const char* kStaticRoadblockGoal = copy::rdata_00890904.field_00;
}

constinit PursuitSupportSettings pursuitSupportSettings{
    150.0f,
    400.0f,
    {
        kPursuitGoal,
        kPursuitGoal, kPursuitGoal,
        kHeadOnRamGoal, kHeadOnRamGoal,
        kStaticRoadblockGoal, kStaticRoadblockGoal, kStaticRoadblockGoal, kStaticRoadblockGoal,
        kPursuitGoal,
        kPursuitGoal,
        kPursuitGoal, kPursuitGoal, kPursuitGoal,
    },
};
}  // namespace nfs::ai::cop::detail

namespace nfs::ai {
namespace {
using Grow = unsigned NFS_THISCALL(void*, unsigned);
struct SupportVectorTable { void* unk_0[3]; Grow* grow; };
static_assert(offsetof(SupportVectorTable, grow) == 0xc);

void AppendVehicle(cop::SupportAssignment& assignment, void* vehicle) {
    auto* const vector = &assignment.vectorTable;
    const unsigned count = static_cast<unsigned>(assignment.count);
    if (count >= assignment.capacity) {
        const unsigned wanted = cop::TableOf<SupportVectorTable>(vector).grow(vector, count + 1u);
        array::WordVecReserve(reinterpret_cast<array::wordvecdetail::WordVec*>(vector), wanted);
    }
    // Growth and the store can change the count. Keep both later reads fresh.
    auto* const slot = reinterpret_cast<void**>(reinterpret_cast<unsigned>(assignment.cars) +
                                              static_cast<unsigned>(assignment.count) * 4u);
    if (slot != nullptr) *slot = vehicle;
    assignment.count = static_cast<int>(static_cast<unsigned>(assignment.count) + 1u);
}

void ReportRequestReady() {
    // Native 41F267 hashes the channel before constructing the message.
    const unsigned channel = HashString(reinterpret_cast<const char*>(NFS_AT(rdata_00891228)));
    alignas(4) unsigned storage[5];
    auto* const packet = static_cast<unsigned*>(message::MReqBackup_MReqBackup(storage, 0x10));
    packet[1] = channel;
    frontend::Hermes_Message_Deliver(packet);
}
}

unsigned AICopManager::FillSupportRequestArgument(cop::SupportAssignment* const volatile& incoming) {
    cop::SupportAssignment* assignment = incoming;
    cop::SupportRequest* const request = assignment->request;
    const char* const* goals = nullptr;
    int wanted = 0;
    switch (request->kind) {
    case 1: goals = cop::SupportSettings().Goals(cop::SupportGoalRow::SinglePursuit); wanted = 1; break;
    case 2: goals = cop::SupportSettings().Goals(cop::SupportGoalRow::PairedPursuit); wanted = 2; break;
    case 3: goals = cop::SupportSettings().Goals(cop::SupportGoalRow::HeadOnRam); wanted = 2; break;
    case 4: goals = cop::SupportSettings().Goals(cop::SupportGoalRow::StaticRoadblock); wanted = 4; break;
    default: break;
    }
    // These are held once, even if callbacks replace the physical request cell.
    int index = assignment->count;
    const int chance = request->heavyVehicleChance;
    while (index < wanted) {
        const unsigned product = sim::SimulationRandom::Shared().Next() * 100u;
        const int roll = __builtin_bit_cast(int, product) >> 16;
        const char* const model = roll < chance
            ? reinterpret_cast<const char*>(NFS_AT(copSuvName))
            : reinterpret_cast<const char*>(NFS_AT(copSuvLightName));
        void* const vehicle = FindAvailableVehicle(model);
        if (vehicle == nullptr) break;
        AppendVehicle(*assignment, vehicle);
        void* const driver = stl::SortedFindValue8(cop::Registry(vehicle), CodeAddress(0x004038e0u));
        if (driver != nullptr) {
            const unsigned goal = HashString(goals[index]);
            cop::TableOf<cop::SupportDriverTable>(driver).supportGoal(driver, goal);
        }
        // Native 41F242 rereads the true incoming cell after every callback.
        if (incoming->request->kind == 3) {
            spawnCooldown = 3.0f;
            if (index == wanted - 1) ReportRequestReady();
        }
        index = static_cast<int>(static_cast<unsigned>(index) + 1u);
        if (index < wanted) assignment = incoming;
    }
    if (!(spawnCooldown < *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)))) return 0;
    return index == wanted ? 1u : 0u;
}

unsigned AICopManager::FillSupportRequest(cop::SupportAssignment& assignment) {
    cop::SupportAssignment* incoming = &assignment;
    return FillSupportRequestArgument(incoming);
}
}

namespace nfs::message {
namespace {
__attribute__((noipa))
unsigned FillSupportRequestIncoming(ai::AICopManager* self,
                                    ai::cop::SupportAssignment* const volatile* incoming) {
    return self->FillSupportRequestArgument(*incoming);
}
}
unsigned NFS_THISCALL __attribute__((naked)) FillRequestedUnits_41f130(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&FillSupportRequestIncoming));
}
}
NFS_BIND_CODE(0x0041f130, nfs::message::FillRequestedUnits_41f130);
NFS_DIAGNOSTIC_CODE(0x0041f130, nfs::message::FillRequestedUnits_41f130);
