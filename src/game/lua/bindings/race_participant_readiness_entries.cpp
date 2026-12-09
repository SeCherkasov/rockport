#include "core/original.h"
#include "game/lua/bindings/race_participant_readiness.h"
#include "core/hook.h"
#include "game/lua/original_data/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::audio {
void* NFS_THISCALL MAIEngineRev_MAIEngineRev(void*, int, int, int, int);
}
namespace nfs::message { void* NFS_THISCALL Post_654af0(void*, unsigned); }

namespace nfs::lua {
__attribute__((naked, noipa)) void RaceParticipantReadiness::SetStaging(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SetStagingIncoming) : "memory");
}

// The original staging formal becomes a pointer to the outgoing Post channel.
// Keep that very word pending through hashing and construction: either callback
// can reach it through the published pointer. The message occupies 32 bytes.
__attribute__((naked, noipa)) void RaceParticipantReadiness::PublishEngineRev(volatile unsigned*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%esi\n\t.cfi_offset 6,-12\n\tsubl $32,%%esp\n\t"
        "movl 8(%%ebp),%%edx\n\tpushl %%ecx\n\tmovl %%esp,(%%edx)\n\t"
        "movl %%esp,%%esi\n\tpushl $%c[text]\n\tcall %c[hash]\n\taddl $4,%%esp\n\t"
        "pushl $0\n\tpushl $0\n\tpushl $-1\n\tpushl $0\n\t"
        "leal 20(%%esp),%%ecx\n\tmovl %%eax,(%%esi)\n\tcall %c[construct]\n\t"
        "movl %%eax,%%ecx\n\tcall %c[post]\n\taddl $32,%%esp\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\tleave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [text] "i"(&::nfs::copy::raw::rdata_008A4268[0]),
            [hash] "i"(&::nfs::HashString),
            [construct] "i"(&::nfs::audio::MAIEngineRev_MAIEngineRev),
            [post] "i"(&::nfs::message::Post_654af0) : "memory");
}
} // namespace nfs::lua

NFS_BIND_CODE(0x0060df70, nfs::lua::RaceParticipantReadiness::SetStaging);
NFS_DIAGNOSTIC_CODE(0x0060df70, nfs::lua::RaceParticipantReadiness::SetStaging);
NFS_BIND_CODE(0x0060e0a0, nfs::lua::RaceParticipantReadiness::AllHumanPlayersDone);
NFS_DIAGNOSTIC_CODE(0x0060e0a0, nfs::lua::RaceParticipantReadiness::AllHumanPlayersDone);
NFS_BIND_CODE(0x0060e160, nfs::lua::RaceParticipantReadiness::NotifyCountdownDone);
NFS_DIAGNOSTIC_CODE(0x0060e160, nfs::lua::RaceParticipantReadiness::NotifyCountdownDone);
