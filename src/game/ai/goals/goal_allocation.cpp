#include "game/ai/goals/goal.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"

namespace nfs::ai {

namespace {

Goal* __attribute__((noipa, force_align_arg_pointer)) DeleteGoalStorage(
    Goal* self, const volatile unsigned char* flags) {
    self->Destroy();
    if ((*flags & 1u) != 0 && self != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(Goal), nullptr);
    }
    return self;
}

}  // namespace

Goal* NFS_THISCALL Goal::Delete(Goal*, unsigned) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        :: "i"(&DeleteGoalStorage) : "memory");
}

template<GoalProfile Profile>
Goal* NFS_THISCALL Goal::DeleteAs(Goal* self, unsigned flags) {
    self->DestroyAs(Profile);
    constexpr unsigned bytes = Profile == GoalProfile::ConditionalTraffic ? 0x1c : 0x18;
    if ((flags & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, bytes, nullptr);
    }
    return self;
}

template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::ConditionalTraffic>(Goal*, unsigned);
template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::Stop>(Goal*, unsigned);
template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::Idle>(Goal*, unsigned);
template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::Traffic>(Goal*, unsigned);
template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::TrafficDamage>(Goal*, unsigned);
template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::Recovery>(Goal*, unsigned);
template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::Pursuit>(Goal*, unsigned);
template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::PursuitVariant2>(Goal*, unsigned);
template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::PursuitVariant3>(Goal*, unsigned);
template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::OffsetRace>(Goal*, unsigned);
template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::Race>(Goal*, unsigned);
template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::HelicopterPursuit>(Goal*, unsigned);
template Goal* NFS_THISCALL Goal::DeleteAs<GoalProfile::HelicopterExit>(Goal*, unsigned);

}  // namespace nfs::ai

NFS_BIND_CODE(0x004353d0, nfs::ai::Goal::Delete);
NFS_DIAGNOSTIC_CODE(0x004353d0, nfs::ai::Goal::Delete);
NFS_BIND_CODE(0x0043c1f0, nfs::ai::Goal::Delete);
NFS_BIND_CODE(0x004380f0, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::ConditionalTraffic>);
NFS_DIAGNOSTIC_CODE(0x004380f0, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::ConditionalTraffic>);
NFS_BIND_CODE(0x00438120, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::Stop>);
NFS_DIAGNOSTIC_CODE(0x00438120, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::Stop>);
NFS_BIND_CODE(0x0043b630, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::Idle>);
NFS_DIAGNOSTIC_CODE(0x0043b630, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::Idle>);
NFS_BIND_CODE(0x0043b6f0, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::Traffic>);
NFS_DIAGNOSTIC_CODE(0x0043b6f0, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::Traffic>);
NFS_BIND_CODE(0x0043b7c0, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::TrafficDamage>);
NFS_DIAGNOSTIC_CODE(0x0043b7c0, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::TrafficDamage>);
NFS_BIND_CODE(0x0043b970, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::Recovery>);
NFS_DIAGNOSTIC_CODE(0x0043b970, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::Recovery>);
NFS_BIND_CODE(0x0043ba70, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::Pursuit>);
NFS_DIAGNOSTIC_CODE(0x0043ba70, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::Pursuit>);
NFS_BIND_CODE(0x0043bb70, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::PursuitVariant2>);
NFS_DIAGNOSTIC_CODE(0x0043bb70, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::PursuitVariant2>);
NFS_BIND_CODE(0x0043bcd0, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::PursuitVariant3>);
NFS_DIAGNOSTIC_CODE(0x0043bcd0, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::PursuitVariant3>);
NFS_BIND_CODE(0x0043be10, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::OffsetRace>);
NFS_DIAGNOSTIC_CODE(0x0043be10, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::OffsetRace>);
NFS_BIND_CODE(0x0043bf80, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::Race>);
NFS_DIAGNOSTIC_CODE(0x0043bf80, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::Race>);
NFS_BIND_CODE(0x0043c050, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::HelicopterPursuit>);
NFS_DIAGNOSTIC_CODE(0x0043c050, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::HelicopterPursuit>);
NFS_BIND_CODE(0x0043c120, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::HelicopterExit>);
NFS_DIAGNOSTIC_CODE(0x0043c120, nfs::ai::Goal::DeleteAs<nfs::ai::GoalProfile::HelicopterExit>);
