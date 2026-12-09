#include "game/lua/bindings/race_participant_commands.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::message {
void* NFS_THISCALL InitId_6045b0(void*, unsigned);
void* NFS_THISCALL Post_654af0(void*, unsigned);
}

namespace nfs::lua {
__attribute__((naked, noipa)) void RaceParticipantCommands::KnockoutRacer(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&KnockoutIncoming) : "memory");
}

// The original input word becomes a pointer to the actual pending Post channel.
// The constructor can reach that cell; Post must consume the same physical word.
__attribute__((naked, noipa)) void RaceParticipantCommands::AnnounceKnockout(void*, volatile unsigned*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tsubl $20,%%esp\n\t"
        "pushl $0x20d60dbf\n\tmovl 8(%%ebp),%%eax\n\tmovl 8(%%eax),%%eax\n\t"
        "movl 12(%%ebp),%%edx\n\tmovl %%esp,(%%edx)\n\tpushl %%eax\n\t"
        "leal 8(%%esp),%%ecx\n\tcall %c[construct]\n\t"
        "movl %%eax,%%ecx\n\tcall %c[post]\n\taddl $20,%%esp\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [construct] "i"(&message::InitId_6045b0),
            [post] "i"(&message::Post_654af0) : "memory");
}
} // namespace nfs::lua

NFS_BIND_CODE(0x0060a5b0, nfs::lua::RaceParticipantCommands::AddPlayer);
NFS_DIAGNOSTIC_CODE(0x0060a5b0, nfs::lua::RaceParticipantCommands::AddPlayer);
NFS_BIND_CODE(0x00611440, nfs::lua::RaceParticipantCommands::KnockoutRacer);
NFS_DIAGNOSTIC_CODE(0x00611440, nfs::lua::RaceParticipantCommands::KnockoutRacer);
NFS_BIND_CODE(0x00611700, nfs::lua::RaceParticipantCommands::SetRacerGoal);
NFS_DIAGNOSTIC_CODE(0x00611700, nfs::lua::RaceParticipantCommands::SetRacerGoal);
