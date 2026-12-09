#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/ai_asset_names.h"
#include "game/ai/pursuit/aivehiclepursuit.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/ai/pursuit/pursuit_modes_interfaces.h"
#include "game/ai/targets/target.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/hash.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void NFS_THISCALL AIVehicle_SetGoal(void*, const unsigned*);
}

namespace nfs::ai {
namespace {
using namespace pursuitmode;
using activation::Table;
using Word = unsigned __attribute__((may_alias));
void* VehicleAI(AIVehiclePursuit& owner) { return owner.base.base.pad_4c; }
AIVehiclePursuit& Owner(void* pursuit) {
    return *reinterpret_cast<AIVehiclePursuit*>(static_cast<unsigned char*>(pursuit) - 0x758);
}
unsigned HelicopterKind() {
    return static_cast<const volatile unsigned&>(::nfs::car::HelicopterVehicleKind());
}
bool IsHelicopterState(void* state) {
    const auto* const name = static_cast<const activation::NamedState*>(
        Table<StateTable>(state)->name(state));
    unsigned key = name->key;
    // Keep the native key read before the fresh global-kind read.
    asm volatile("" : "+r"(key) : : "memory");
    return key == HelicopterKind();
}
}

void NFS_THISCALL AIVehiclePursuit::MarkWithinEngagementRadius(unsigned* pursuitTable) {
    static_assert(offsetof(AIVehiclePursuit, field_77a) -
                  offsetof(AIVehiclePursuit, field_758) == 0x22);
    static_cast<volatile AIVehiclePursuit&>(Owner(pursuitTable)).field_77a = 1;
}

void AIVehiclePursuit::SetPursuitEnabled(unsigned enabled) {
    void* const pursuit = &field_758;
    Table<pursuitmode::PursuitTable>(pursuit)->enable(pursuit, enabled);
}

void NFS_THISCALL AIVehiclePursuit::SetInPursuitEntry(unsigned*, unsigned) {
    constexpr auto offset = offsetof(AIVehiclePursuit, sirenEligible)
                            - offsetof(AIVehiclePursuit, field_758);
    asm volatile("movb 4(%%esp), %%al\n\tmovb %%al, %c0(%%ecx)\n\tret $4"
                 :: "i"(offset) : "eax", "memory");
}

void NFS_THISCALL AIVehiclePursuit::SetBreakerEntry(unsigned*, unsigned) {
    constexpr auto offset = offsetof(AIVehiclePursuit, field_761)
                            - offsetof(AIVehiclePursuit, field_758);
    asm volatile("movb 4(%%esp), %%al\n\tmovb %%al, %c0(%%ecx)\n\tret $4"
                 :: "i"(offset) : "eax", "memory");
}

void AIVehiclePursuit::DisablePursuitState() {
    void* const vehicle = VehicleAI(*this);
    void* const state = Table<VehicleTable>(vehicle)->state(vehicle);
    Table<StateTable>(state)->disable(state, 0x7000u);
}

void AIVehiclePursuit::EndPursuit() {
    SetPursuitEnabled(0);
    DisablePursuitState();
}

AITarget* AIVehiclePursuit::GetPursuitTarget() {
    void* const vehicle = VehicleAI(*this);
    auto* const target = static_cast<AITarget*>(Table<VehicleTable>(vehicle)->target(vehicle));
    if (target->active == 0) return nullptr;
    // The active test does not license reusing the first returned pointer.
    return static_cast<AITarget*>(Table<VehicleTable>(vehicle)->target(vehicle));
}

AITarget* AIVehiclePursuit::GetPursuitRequest() {
    void* const pursuit = &field_758;
    if (Table<pursuitmode::PursuitTable>(pursuit)->active(pursuit) != 0) return nullptr;
    return GetPursuitTarget();
}

void AIVehiclePursuit::ClearPursuitTarget() {
    void* const vehicle = VehicleAI(*this);
    auto* const target = static_cast<AITarget*>(Table<VehicleTable>(vehicle)->target(vehicle));
    target->Clear();
}

void AIVehiclePursuit::StartPatrol() {
    SetPursuitEnabled(0);
    ClearPursuitTarget();
    const unsigned goal = HashString(reinterpret_cast<const char*>(NFS_AT(rdata_00891540)));
    attrib::AIVehicle_SetGoal(&base.base, &goal);
}

unsigned AIVehiclePursuit::SelectFleeGoal(volatile unsigned& goalHome) {
    unsigned goal = HashString(reinterpret_cast<const char*>(NFS_AT(fleePursuitGoalName)));
    void* const vehicle = VehicleAI(*this);
    const auto* const table = Table<VehicleTable>(vehicle);
    // 4233A9 publishes the fallback in the saved-ECX cell before asking
    // for the owner. Keep the comparison key separate from that cell.
    goalHome = goal;
    auto* const registryOwner = static_cast<copcar::RegistryOwner*>(table->owner(vehicle));
    void* const state = stl::SortedFindValue8(registryOwner->registry, CodeAddress(0x004040e0u));
    if (state != nullptr && IsHelicopterState(state)) {
        goal = HashString(reinterpret_cast<const char*>(NFS_AT(rdata_00891174)));
        goalHome = goal;
    }
    return goal;
}

void AIVehiclePursuit::ReplaceFleeGoal(unsigned goal, volatile unsigned& goalHome) {
    void* const vehicle = VehicleAI(*this);
    const auto* const current = static_cast<const volatile Word*>(Table<VehicleTable>(vehicle)->goal(vehicle));
    if (*current == goal) return;
    auto& owner = base.base;
    void* const action = owner.pendingGoalAction;
    if (action != nullptr) {
        Table<PendingActionTable>(action)->destroy(action, 1);
        // The destroy callback may change the owner. Native clears after it.
        owner.pendingGoalAction = nullptr;
    }
    owner.currentGoalKey = *reinterpret_cast<const volatile Word*>(NFS_AT(sharedNullGameKey));
    attrib::AIVehicle_SetGoal(&owner, const_cast<const unsigned*>(&goalHome));
}

void AIVehiclePursuit::StartFleeIncoming(void* pursuit, volatile unsigned* goalHome) {
    auto& owner = Owner(pursuit);
    owner.DisablePursuitState();
    const unsigned goal = owner.SelectFleeGoal(*goalHome);
    owner.ReplaceFleeGoal(goal, *goalHome);
}

void NFS_THISCALL AIVehiclePursuit::StartFleeEntry(void*) {
    // Match the native saved-register cells, including the live E-4 key.
    asm volatile(
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-12\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-20\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-24\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 16(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P[run]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,20\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [run] "i"(&StartFleeIncoming) : "memory");
}

unsigned AIVehiclePursuit::SelectRoadBlockGoal() {
    void* const vehicle = VehicleAI(*this);
    void* const state = Table<VehicleTable>(vehicle)->state(vehicle);
    const char* const name = IsHelicopterState(state)
        ? reinterpret_cast<const char*>(NFS_AT(rdata_00891550))
        : reinterpret_cast<const char*>(NFS_AT(rdata_00890904));
    return HashString(name);
}

void AIVehiclePursuit::StartRoadBlock() {
    EnablePursuitState();
    SetPursuitEnabled(1);
    ClearPursuitTarget();
    const unsigned goal = SelectRoadBlockGoal();
    attrib::AIVehicle_SetGoal(&base.base, &goal);
}

void AIVehiclePursuit::RunInPositionGoal() {
    attrib::AIVehicle_SetGoal(&base.base, const_cast<const unsigned*>(&inPositionGoalKey));
}

unsigned char AIVehiclePursuit::TryStartSupportGoal() {
    const unsigned none = HashString(nullptr);
    if (supportGoalKey == none) return 0;
    attrib::AIVehicle_SetGoal(&base.base, const_cast<const unsigned*>(&supportGoalKey));
    return 1;
}

void AIVehiclePursuit::SetInPositionGoal(const unsigned* goal) {
    inPositionGoalKey = *reinterpret_cast<const volatile Word*>(goal);
}

void NFS_THISCALL EndPursuit_409820(void* self) { Owner(self).EndPursuit(); }
unsigned NFS_THISCALL SetSupportGoalEntry(void* pursuit, unsigned key) {
    static_assert(offsetof(AIVehiclePursuit, supportGoalKey) -
                  offsetof(AIVehiclePursuit, field_758) == 0x48);
    Owner(pursuit).supportGoalKey = key;
    return key;
}
void* NFS_THISCALL PursuitTarget_409860(void* self) { return Owner(self).GetPursuitTarget(); }
void* NFS_THISCALL PursuitRequest_409890(void* self) { return Owner(self).GetPursuitRequest(); }
void NFS_THISCALL StartPatrol_423320(void* self) { Owner(self).StartPatrol(); }
void NFS_THISCALL AIVehiclePursuit_StartRoadBlock(void* self) { Owner(self).StartRoadBlock(); }
void NFS_THISCALL DoInPositionGoal_4234d0(void* self) { Owner(self).RunInPositionGoal(); }
unsigned char NFS_THISCALL StartSupportGoal_4234e0(void* self) { return Owner(self).TryStartSupportGoal(); }
unsigned NFS_THISCALL SetPursuitInPositionOffset(void* face, const unsigned* source) {
    static_assert(offsetof(AIVehiclePursuit, inPositionOffset) -
                  offsetof(AIVehiclePursuit, field_758) == 0x30);
    auto* const destination = static_cast<volatile unsigned*>(Owner(face).inPositionOffset);
    auto* const input = static_cast<const volatile unsigned*>(source);
    destination[0] = input[0];
    destination[1] = input[1];
    const unsigned last = input[2];
    destination[2] = last;
    return last;
}
void NFS_THISCALL SetInPositionGoal_432380(void* self, const unsigned* goal) { Owner(self).SetInPositionGoal(goal); }
} // namespace nfs::ai

NFS_BIND_CODE(0x00409820, nfs::ai::EndPursuit_409820);
NFS_DIAGNOSTIC_CODE(0x00409820, nfs::ai::EndPursuit_409820);
NFS_BIND_CODE(0x00409850, nfs::ai::SetSupportGoalEntry);
NFS_DIAGNOSTIC_CODE(0x00409850, nfs::ai::SetSupportGoalEntry);
NFS_BIND_CODE(0x00409860, nfs::ai::PursuitTarget_409860);
NFS_DIAGNOSTIC_CODE(0x00409860, nfs::ai::PursuitTarget_409860);
NFS_BIND_CODE(0x00409890, nfs::ai::PursuitRequest_409890);
NFS_DIAGNOSTIC_CODE(0x00409890, nfs::ai::PursuitRequest_409890);
NFS_BIND_CODE(0x00423320, nfs::ai::StartPatrol_423320);
NFS_DIAGNOSTIC_CODE(0x00423320, nfs::ai::StartPatrol_423320);
NFS_BIND_CODE(0x00423370, nfs::ai::AIVehiclePursuit::StartFleeEntry);
NFS_DIAGNOSTIC_CODE(0x00423370, nfs::ai::AIVehiclePursuit::StartFleeEntry);
NFS_BIND_CODE(0x00423430, nfs::ai::AIVehiclePursuit_StartRoadBlock);
NFS_DIAGNOSTIC_CODE(0x00423430, nfs::ai::AIVehiclePursuit_StartRoadBlock);
NFS_BIND_CODE(0x004234d0, nfs::ai::DoInPositionGoal_4234d0);
NFS_DIAGNOSTIC_CODE(0x004234d0, nfs::ai::DoInPositionGoal_4234d0);
NFS_BIND_CODE(0x004234e0, nfs::ai::StartSupportGoal_4234e0);
NFS_DIAGNOSTIC_CODE(0x004234e0, nfs::ai::StartSupportGoal_4234e0);
NFS_BIND_CODE(0x00432380, nfs::ai::SetInPositionGoal_432380);
NFS_DIAGNOSTIC_CODE(0x00432380, nfs::ai::SetInPositionGoal_432380);

NFS_BIND_CODE(0x00432350, nfs::ai::SetPursuitInPositionOffset);
NFS_DIAGNOSTIC_CODE(0x00432350, nfs::ai::SetPursuitInPositionOffset);

NFS_BIND_CODE(0x00432440, nfs::ai::AIVehiclePursuit::MarkWithinEngagementRadius);
NFS_DIAGNOSTIC_CODE(0x00432440, nfs::ai::AIVehiclePursuit::MarkWithinEngagementRadius);
NFS_BIND_CODE(0x004322c0, nfs::ai::AIVehiclePursuit::SetInPursuitEntry);
NFS_DIAGNOSTIC_CODE(0x004322c0, nfs::ai::AIVehiclePursuit::SetInPursuitEntry);
NFS_BIND_CODE(0x004323a0, nfs::ai::AIVehiclePursuit::SetBreakerEntry);
NFS_DIAGNOSTIC_CODE(0x004323a0, nfs::ai::AIVehiclePursuit::SetBreakerEntry);
