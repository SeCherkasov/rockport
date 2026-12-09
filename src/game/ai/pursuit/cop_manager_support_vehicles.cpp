#include "game/ai/ai_asset_names.h"
#include "core/hash.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/ai/pursuit/pursuit_support_settings.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {
using Grow = unsigned NFS_THISCALL(void*, unsigned);
struct SupportVectorTable { void* unk_0[3]; Grow* grow; };
static_assert(offsetof(SupportVectorTable, grow) == 0xc);
void AppendSupportVehicle(cop::SupportAssignment& assignment, void* vehicle) {
    auto* const vector = &assignment.vectorTable;
    const unsigned count = static_cast<unsigned>(assignment.count);
    if (count >= assignment.capacity) {
        const unsigned wanted = cop::TableOf<SupportVectorTable>(vector).grow(vector, count + 1u);
        using Reserve = void NFS_THISCALL(void*, unsigned);
        CodeAt<Reserve>(0x0041ae90u)(vector, wanted);
    }
    const unsigned currentCount = static_cast<unsigned>(assignment.count);
    void** const first = assignment.cars;
    auto* const slot = reinterpret_cast<void**>(reinterpret_cast<unsigned>(first) + currentCount * 4u);
    if (slot != nullptr) *slot = vehicle;
    assignment.count = static_cast<int>(static_cast<unsigned>(assignment.count) + 1u);
}
unsigned SupportGoal(const char* name) {
    // This separate native hash entry has no public C++ owner declaration.
    return ::nfs::HashString_5cc240(name);
}
}

unsigned AICopManager::PrepareLeaderSupportArgument(cop::SupportAssignment* const volatile& argument) {
    cop::SupportAssignment* assignment = argument;
    const char* models[3] = {
        reinterpret_cast<const char*>(NFS_AT(copCrossName)),
        reinterpret_cast<const char*>(NFS_AT(copSportHenchName)),
        reinterpret_cast<const char*>(NFS_AT(copSportHenchName))};
    float offsets[3][4] = {{0.0f, 0.0f, -20.0f, 0.0f},
                          {-4.0f, 0.0f, -24.0f, 0.0f},
                          {4.0f, 0.0f, -24.0f, 0.0f}};
    const char* const* goals;
    int wanted;
    switch (assignment->leaderRequest->kind) {
    case 5: goals = cop::SupportSettings().Goals(cop::SupportGoalRow::LeaderKind5); wanted = 1; break;
    case 6: goals = cop::SupportSettings().Goals(cop::SupportGoalRow::LeaderKind6); wanted = 1; break;
    case 7: goals = cop::SupportSettings().Goals(cop::SupportGoalRow::LeaderFormation); wanted = 3; break;
    default: goals = reinterpret_cast<const char* const*>(assignment); wanted = 0; break;
    }
    int index = assignment->count;
    while (index < wanted) {
        // The first pass retains the initial request; later iterations reload
        // its physical argument cell (41f576).
        void* const vehicle = FindAvailableVehicle(models[index]);
        if (vehicle == nullptr) break;
        AppendSupportVehicle(*assignment, vehicle);
        void* const driver = stl::SortedFindValue8(cop::Registry(vehicle), CodeAddress(0x004038e0u));
        if (driver != nullptr) {
            const unsigned goal = SupportGoal(goals[index]);
            cop::TableOf<cop::SupportDriverTable>(driver).supportGoal(driver, goal);
            cop::TableOf<cop::SupportDriverTable>(driver).offset(driver, offsets[index]);
            const unsigned none = SupportGoal(nullptr);
            cop::TableOf<cop::SupportDriverTable>(driver).inPositionGoal(driver, &none);
        }
        index = static_cast<int>(static_cast<unsigned>(index) + 1u);
        if (index < wanted) assignment = argument;
    }
    return index == wanted ? 1u : 0u;
}
unsigned AICopManager::PrepareLeaderSupport(cop::SupportAssignment& assignment) {
    cop::SupportAssignment* argument = &assignment;
    return PrepareLeaderSupportArgument(argument);
}
}  // namespace nfs::ai
