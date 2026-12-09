#include "game/frontend/settings/online_settings_row.h"

#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct OnlineSettingsRowEntries {
    static unsigned NFS_THISCALL ToggleFlag50f650(OnlineSettingsRow* row,
                                                 unsigned, unsigned key) {
        unsigned reply = row->ToggleStoredFlag(OnlineOptionFlag::Field174, key);
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }

    static unsigned NFS_THISCALL ToggleWarning50f710(OnlineSettingsRow* row,
                                                    unsigned, unsigned key) {
        unsigned reply = row->ToggleStoredFlag(OnlineOptionFlag::BadConnectionWarning, key);
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }

    static unsigned DrawFlagIncoming(OnlineSettingsRow* row, unsigned incomingEax) {
        return row->DrawStoredFlagOpaque(OnlineOptionFlag::Field174, incomingEax);
    }

    static unsigned DrawWarningIncoming(OnlineSettingsRow* row, unsigned incomingEax) {
        return row->DrawStoredFlagOpaque(OnlineOptionFlag::BadConnectionWarning, incomingEax);
    }

    static unsigned DrawConnectionIncoming(OnlineSettingsRow* row, unsigned incomingEax) {
        return row->DrawConnectionStateOpaque(incomingEax);
    }

    // MOV AL and null-label branches preserve the native incoming upper bits.
    // Capture the actual register before any C++ prologue can repurpose it.
    __attribute__((naked, noipa))
    static unsigned NFS_THISCALL DrawFlag51b360(OnlineSettingsRow*) {
        asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                     :: "i"(&DrawFlagIncoming) : "memory");
    }

    __attribute__((naked, noipa))
    static unsigned NFS_THISCALL DrawWarning51b4a0(OnlineSettingsRow*) {
        asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                     :: "i"(&DrawWarningIncoming) : "memory");
    }

    __attribute__((naked, noipa))
    static unsigned NFS_THISCALL DrawConnection51b410(OnlineSettingsRow*) {
        asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                     :: "i"(&DrawConnectionIncoming) : "memory");
    }

    static unsigned NFS_THISCALL ApplyCount50fd40(OnlineSettingsRow* row,
                                                 unsigned, unsigned key) {
        unsigned reply = row->ApplySessionCount(key);
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }

    static unsigned NFS_THISCALL SetUpCount50fd80(OnlineSettingsRow* row) {
        return row->SetUpSessionCount();
    }

    static unsigned NFS_THISCALL DrawCount51bdc0(OnlineSettingsRow* row) {
        return row->DrawSessionCount();
    }
};
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050f650, nfs::frontend::OnlineSettingsRowEntries::ToggleFlag50f650);
NFS_DIAGNOSTIC_CODE(0x0050f650, nfs::frontend::OnlineSettingsRowEntries::ToggleFlag50f650);
NFS_BIND_CODE(0x0050f710, nfs::frontend::OnlineSettingsRowEntries::ToggleWarning50f710);
NFS_DIAGNOSTIC_CODE(0x0050f710, nfs::frontend::OnlineSettingsRowEntries::ToggleWarning50f710);
NFS_BIND_CODE(0x0051b360, nfs::frontend::OnlineSettingsRowEntries::DrawFlag51b360);
NFS_DIAGNOSTIC_CODE(0x0051b360, nfs::frontend::OnlineSettingsRowEntries::DrawFlag51b360);
NFS_BIND_CODE(0x0051b4a0, nfs::frontend::OnlineSettingsRowEntries::DrawWarning51b4a0);
NFS_DIAGNOSTIC_CODE(0x0051b4a0, nfs::frontend::OnlineSettingsRowEntries::DrawWarning51b4a0);
NFS_BIND_CODE(0x0051b410, nfs::frontend::OnlineSettingsRowEntries::DrawConnection51b410);
NFS_DIAGNOSTIC_CODE(0x0051b410, nfs::frontend::OnlineSettingsRowEntries::DrawConnection51b410);
NFS_BIND_CODE(0x0050fd40, nfs::frontend::OnlineSettingsRowEntries::ApplyCount50fd40);
NFS_DIAGNOSTIC_CODE(0x0050fd40, nfs::frontend::OnlineSettingsRowEntries::ApplyCount50fd40);
NFS_BIND_CODE(0x0050fd80, nfs::frontend::OnlineSettingsRowEntries::SetUpCount50fd80);
NFS_DIAGNOSTIC_CODE(0x0050fd80, nfs::frontend::OnlineSettingsRowEntries::SetUpCount50fd80);
NFS_BIND_CODE(0x0051bdc0, nfs::frontend::OnlineSettingsRowEntries::DrawCount51bdc0);
NFS_DIAGNOSTIC_CODE(0x0051bdc0, nfs::frontend::OnlineSettingsRowEntries::DrawCount51bdc0);
