#include "game/frontend/settings/online_profile_settings_row.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
struct OnlineProfileSettingsRowEntries {
    static unsigned NFS_THISCALL DrawText3c(OnlineProfileSettingsRow* self) {
        return self->DrawProfileText(OnlineProfileText::Field3c);
    }

    static unsigned NFS_THISCALL DrawTextFc(OnlineProfileSettingsRow* self) {
        return self->DrawProfileText(OnlineProfileText::FieldFc);
    }

    static unsigned NFS_THISCALL DrawOwnedText(OnlineProfileSettingsRow* self) {
        return self->DrawOwnedText();
    }

    static unsigned NFS_THISCALL DrawMemberText(OnlineProfileSettingsRow* self) {
        return self->DrawMemberText();
    }

    static unsigned NFS_THISCALL DrawMemberPresence(OnlineProfileSettingsRow* self) {
        return self->DrawMemberPresence();
    }

    static unsigned NFS_THISCALL DrawBirthday(OnlineProfileSettingsRow* self) {
        return self->DrawBirthday();
    }

    static unsigned NFS_THISCALL DrawIndexedName(OnlineProfileSettingsRow* self) {
        return self->DrawIndexedName();
    }

    // Null labels and MOV AL paths retain the incoming upper EAX bits.
    static unsigned DrawPresence7cIncoming(OnlineProfileSettingsRow* self, unsigned incomingEax) {
        return self->DrawPresenceOpaque(OnlineProfilePresence::Field7c, incomingEax);
    }

    __attribute__((naked, noipa))
    static unsigned NFS_THISCALL DrawPresence7c(OnlineProfileSettingsRow*) {
        asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                     :: "i"(&DrawPresence7cIncoming) : "memory");
    }

    static unsigned DrawPresence9cIncoming(OnlineProfileSettingsRow* self, unsigned incomingEax) {
        return self->DrawPresenceOpaque(OnlineProfilePresence::Field9c, incomingEax);
    }

    __attribute__((naked, noipa))
    static unsigned NFS_THISCALL DrawPresence9c(OnlineProfileSettingsRow*) {
        asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                     :: "i"(&DrawPresence9cIncoming) : "memory");
    }

    static unsigned DrawTitleAdbc52f2Incoming(OnlineProfileSettingsRow* self, unsigned incomingEax) {
        return self->DrawTitleOpaque(0xadbc52f2u, incomingEax);
    }

    __attribute__((naked, noipa))
    static unsigned NFS_THISCALL DrawTitleAdbc52f2(OnlineProfileSettingsRow*) {
        asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                     :: "i"(&DrawTitleAdbc52f2Incoming) : "memory");
    }

    static unsigned DrawTitle03cd7c4cIncoming(OnlineProfileSettingsRow* self, unsigned incomingEax) {
        return self->DrawTitleOpaque(0x03cd7c4cu, incomingEax);
    }

    __attribute__((naked, noipa))
    static unsigned NFS_THISCALL DrawTitle03cd7c4c(OnlineProfileSettingsRow*) {
        asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                     :: "i"(&DrawTitle03cd7c4cIncoming) : "memory");
    }

    static unsigned NFS_THISCALL Toggle14c(OnlineProfileSettingsRow* self,
                                               unsigned, unsigned key) {
        unsigned reply = self->ToggleFlag(OnlineProfileFlag::Field14c, key);
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }

    static unsigned NFS_THISCALL Toggle14d(OnlineProfileSettingsRow* self,
                                               unsigned, unsigned key) {
        unsigned reply = self->ToggleFlag(OnlineProfileFlag::Field14d, key);
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }

    static unsigned NFS_THISCALL ToggleOwner141(OnlineProfileSettingsRow* self,
                                               unsigned, unsigned key) {
        unsigned reply = self->ToggleFlag(OnlineProfileFlag::OwnerField141, key);
        asm volatile("" : "+r"(reply) : : "memory");
        return reply;
    }

    static unsigned ModeIncoming(unsigned kind, unsigned mode, unsigned incomingEax) {
        return OnlineProfilePreferences::ApplyModeMessage(kind, mode, incomingEax);
    }

    // The unmatched message path changes no EAX bits; all five original words
    // remain in their actual caller packet and are removed by RET 20.
    __attribute__((naked, noipa))
    static unsigned NFS_STDCALL SelectMode0(unsigned, unsigned, unsigned, unsigned, unsigned) {
        asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $20"
                     :: "i"(&ModeIncoming) : "memory");
    }

    __attribute__((naked, noipa))
    static unsigned NFS_STDCALL SelectMode2(unsigned, unsigned, unsigned, unsigned, unsigned) {
        asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push $2\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $20"
                     :: "i"(&ModeIncoming) : "memory");
    }

    __attribute__((naked, noipa))
    static unsigned NFS_STDCALL SelectMode1(unsigned, unsigned, unsigned, unsigned, unsigned) {
        asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push $1\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $20"
                     :: "i"(&ModeIncoming) : "memory");
    }

};
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005210b0, nfs::frontend::OnlineProfileSettingsRowEntries::DrawText3c);
NFS_DIAGNOSTIC_CODE(0x005210b0, nfs::frontend::OnlineProfileSettingsRowEntries::DrawText3c);
NFS_BIND_CODE(0x00520a50, nfs::frontend::OnlineProfileSettingsRowEntries::DrawTextFc);
NFS_DIAGNOSTIC_CODE(0x00520a50, nfs::frontend::OnlineProfileSettingsRowEntries::DrawTextFc);
NFS_BIND_CODE(0x00520340, nfs::frontend::OnlineProfileSettingsRowEntries::DrawOwnedText);
NFS_DIAGNOSTIC_CODE(0x00520340, nfs::frontend::OnlineProfileSettingsRowEntries::DrawOwnedText);
NFS_BIND_CODE(0x00520b70, nfs::frontend::OnlineProfileSettingsRowEntries::DrawMemberText);
NFS_DIAGNOSTIC_CODE(0x00520b70, nfs::frontend::OnlineProfileSettingsRowEntries::DrawMemberText);
NFS_BIND_CODE(0x00520ca0, nfs::frontend::OnlineProfileSettingsRowEntries::DrawMemberPresence);
NFS_DIAGNOSTIC_CODE(0x00520ca0, nfs::frontend::OnlineProfileSettingsRowEntries::DrawMemberPresence);
NFS_BIND_CODE(0x00521540, nfs::frontend::OnlineProfileSettingsRowEntries::DrawBirthday);
NFS_DIAGNOSTIC_CODE(0x00521540, nfs::frontend::OnlineProfileSettingsRowEntries::DrawBirthday);
NFS_BIND_CODE(0x00521600, nfs::frontend::OnlineProfileSettingsRowEntries::DrawIndexedName);
NFS_DIAGNOSTIC_CODE(0x00521600, nfs::frontend::OnlineProfileSettingsRowEntries::DrawIndexedName);
NFS_BIND_CODE(0x005211b0, nfs::frontend::OnlineProfileSettingsRowEntries::DrawPresence7c);
NFS_DIAGNOSTIC_CODE(0x005211b0, nfs::frontend::OnlineProfileSettingsRowEntries::DrawPresence7c);
NFS_BIND_CODE(0x005212b0, nfs::frontend::OnlineProfileSettingsRowEntries::DrawPresence9c);
NFS_DIAGNOSTIC_CODE(0x005212b0, nfs::frontend::OnlineProfileSettingsRowEntries::DrawPresence9c);
NFS_BIND_CODE(0x00520df0, nfs::frontend::OnlineProfileSettingsRowEntries::DrawTitleAdbc52f2);
NFS_DIAGNOSTIC_CODE(0x00520df0, nfs::frontend::OnlineProfileSettingsRowEntries::DrawTitleAdbc52f2);
NFS_BIND_CODE(0x00520e50, nfs::frontend::OnlineProfileSettingsRowEntries::DrawTitle03cd7c4c);
NFS_DIAGNOSTIC_CODE(0x00520e50, nfs::frontend::OnlineProfileSettingsRowEntries::DrawTitle03cd7c4c);
NFS_BIND_CODE(0x005216c0, nfs::frontend::OnlineProfileSettingsRowEntries::Toggle14c);
NFS_DIAGNOSTIC_CODE(0x005216c0, nfs::frontend::OnlineProfileSettingsRowEntries::Toggle14c);
NFS_BIND_CODE(0x005205e0, nfs::frontend::OnlineProfileSettingsRowEntries::Toggle14d);
NFS_DIAGNOSTIC_CODE(0x005205e0, nfs::frontend::OnlineProfileSettingsRowEntries::Toggle14d);
NFS_BIND_CODE(0x007aba10, nfs::frontend::OnlineProfileSettingsRowEntries::ToggleOwner141);
NFS_DIAGNOSTIC_CODE(0x007aba10, nfs::frontend::OnlineProfileSettingsRowEntries::ToggleOwner141);
NFS_BIND_CODE(0x00521d40, nfs::frontend::OnlineProfileSettingsRowEntries::SelectMode0);
NFS_DIAGNOSTIC_CODE(0x00521d40, nfs::frontend::OnlineProfileSettingsRowEntries::SelectMode0);
NFS_BIND_CODE(0x00521db0, nfs::frontend::OnlineProfileSettingsRowEntries::SelectMode2);
NFS_DIAGNOSTIC_CODE(0x00521db0, nfs::frontend::OnlineProfileSettingsRowEntries::SelectMode2);
NFS_BIND_CODE(0x00521e20, nfs::frontend::OnlineProfileSettingsRowEntries::SelectMode1);
NFS_DIAGNOSTIC_CODE(0x00521e20, nfs::frontend::OnlineProfileSettingsRowEntries::SelectMode1);
