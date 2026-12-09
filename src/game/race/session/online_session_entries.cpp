#include "game/net/legacy/onlinemanager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {

void* NFS_THISCALL FindByName_735ae0(void* self, const char* name) {
    return static_cast<net::OnlineManager*>(self)->FindParticipant(name);
}

void* NFS_THISCALL FirstFlagged_735b30(void* self) {
    return static_cast<net::OnlineManager*>(self)->FirstFlaggedParticipant();
}

unsigned NFS_THISCALL CountSlots_735aa0(void* self) {
    return static_cast<net::OnlineManager*>(self)->ParticipantCount();
}

void NFS_THISCALL PromoteSlot_735be0(void* self, unsigned index) {
    static_cast<net::OnlineManager*>(self)->PromoteParticipant(index);
}

void NFS_THISCALL OnlineManager_MapRacers2PlayerIDs(void* self) {
    static_cast<net::OnlineManager*>(self)->MapParticipantNames();
}

void* NFS_THISCALL LoadNames_735fd0(void* self, const void* source) {
    return static_cast<net::OnlineManager*>(self)->LoadParticipantNames(source);
}

bool NFS_THISCALL Ready_735380(void* self) {
    return static_cast<net::OnlineManager*>(self)->ReadyForTransfer();
}

unsigned NFS_THISCALL Pending_735620(void* self) {
    return static_cast<net::OnlineManager*>(self)->HasPendingWork();
}

unsigned NFS_THISCALL Ready_736100(void* self) {
    return static_cast<net::OnlineManager*>(self)->ReadyToLeave();
}

void NFS_THISCALL MarkKindFive_736180(void* self) {
    static_cast<net::OnlineManager*>(self)->MarkKindFive();
}

unsigned NFS_THISCALL SetHasEntries_735760(void* self, unsigned char ask) {
    return static_cast<net::OnlineManager*>(self)->SetHasEntries(ask);
}

__attribute__((noipa)) long double TrackBorrowed(net::OnlineManager* self, const volatile float* value) {
    return self->TrackTransfer(*value);
}

__attribute__((naked, noipa)) float NFS_THISCALL Track_7356c0(void*, float) {
    __asm__ volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4" : : "i"(&TrackBorrowed));
}

void NFS_THISCALL ResetKindThree_7357f0(void* self) {
    static_cast<net::OnlineManager*>(self)->ResetTransferState();
}

unsigned NFS_THISCALL Elapsed_735840(void* self) {
    return static_cast<net::OnlineManager*>(self)->Elapsed();
}

__attribute__((noipa)) void SetOffsetBorrowed(net::OnlineManager* self,
                                            const volatile unsigned* stamp) {
    self->SetClockOffset(*stamp);
}

__attribute__((naked, noipa)) void NFS_THISCALL SetOffset_735860(void*, unsigned) {
    __asm__ volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4" : : "i"(&SetOffsetBorrowed));
}

unsigned NFS_THISCALL Deadline_735880(void* self) {
    return static_cast<net::OnlineManager*>(self)->ClockNow();
}

__attribute__((noipa)) void StartClockBorrowed(net::OnlineManager* self,
                        const net::OnlineManager::ClockStartArguments* arguments) {
    self->StartClock(*arguments);
}

__attribute__((naked, noipa)) void NFS_THISCALL StartClock_735960(
    void*, unsigned, float, float, unsigned) {
    __asm__ volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $16" : : "i"(&StartClockBorrowed));
}

long double NFS_THISCALL Remaining_7359f0(void* self, unsigned now) {
    return static_cast<net::OnlineManager*>(self)->Remaining(now);
}

long double NFS_THISCALL HourPhase_735a30(void* self) {
    return static_cast<net::OnlineManager*>(self)->HourPhase();
}

}  // namespace nfs::race

NFS_BIND_CODE(0x00735ae0, nfs::race::FindByName_735ae0);
NFS_DIAGNOSTIC_CODE(0x00735ae0, nfs::race::FindByName_735ae0);
NFS_BIND_CODE(0x00735b30, nfs::race::FirstFlagged_735b30);
NFS_DIAGNOSTIC_CODE(0x00735b30, nfs::race::FirstFlagged_735b30);
NFS_BIND_CODE(0x00735aa0, nfs::race::CountSlots_735aa0);
NFS_DIAGNOSTIC_CODE(0x00735aa0, nfs::race::CountSlots_735aa0);
NFS_BIND_CODE(0x00735be0, nfs::race::PromoteSlot_735be0);
NFS_DIAGNOSTIC_CODE(0x00735be0, nfs::race::PromoteSlot_735be0);
NFS_BIND_CODE(0x00736000, nfs::race::OnlineManager_MapRacers2PlayerIDs);
NFS_DIAGNOSTIC_CODE(0x00736000, nfs::race::OnlineManager_MapRacers2PlayerIDs);
NFS_BIND_CODE(0x00735fd0, nfs::race::LoadNames_735fd0);
NFS_DIAGNOSTIC_CODE(0x00735fd0, nfs::race::LoadNames_735fd0);
NFS_BIND_CODE(0x00735380, nfs::race::Ready_735380);
NFS_DIAGNOSTIC_CODE(0x00735380, nfs::race::Ready_735380);
NFS_BIND_CODE(0x00735620, nfs::race::Pending_735620);
NFS_DIAGNOSTIC_CODE(0x00735620, nfs::race::Pending_735620);
NFS_BIND_CODE(0x00736100, nfs::race::Ready_736100);
NFS_DIAGNOSTIC_CODE(0x00736100, nfs::race::Ready_736100);
NFS_BIND_CODE(0x00736180, nfs::race::MarkKindFive_736180);
NFS_DIAGNOSTIC_CODE(0x00736180, nfs::race::MarkKindFive_736180);
NFS_BIND_CODE(0x00735760, nfs::race::SetHasEntries_735760);
NFS_DIAGNOSTIC_CODE(0x00735760, nfs::race::SetHasEntries_735760);
NFS_BIND_CODE(0x007356c0, nfs::race::Track_7356c0);
NFS_DIAGNOSTIC_CODE(0x007356c0, nfs::race::Track_7356c0);
NFS_BIND_CODE(0x007357f0, nfs::race::ResetKindThree_7357f0);
NFS_DIAGNOSTIC_CODE(0x007357f0, nfs::race::ResetKindThree_7357f0);
NFS_BIND_CODE(0x00735840, nfs::race::Elapsed_735840);
NFS_DIAGNOSTIC_CODE(0x00735840, nfs::race::Elapsed_735840);
NFS_BIND_CODE(0x00735860, nfs::race::SetOffset_735860);
NFS_DIAGNOSTIC_CODE(0x00735860, nfs::race::SetOffset_735860);
NFS_BIND_CODE(0x00735880, nfs::race::Deadline_735880);
NFS_DIAGNOSTIC_CODE(0x00735880, nfs::race::Deadline_735880);
NFS_BIND_CODE(0x00735960, nfs::race::StartClock_735960);
NFS_DIAGNOSTIC_CODE(0x00735960, nfs::race::StartClock_735960);
NFS_BIND_CODE(0x007359f0, nfs::race::Remaining_7359f0);
NFS_DIAGNOSTIC_CODE(0x007359f0, nfs::race::Remaining_7359f0);
NFS_BIND_CODE(0x00735a30, nfs::race::HourPhase_735a30);
NFS_DIAGNOSTIC_CODE(0x00735a30, nfs::race::HourPhase_735a30);
