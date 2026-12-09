#include "game/net/voice/voice_mix_table.h"
#include "core/hook.h"
#include "game/string/byte_string.h"

namespace nfs::net {
__attribute__((naked, noipa)) VoiceMixTableState* VoiceMixTable::Create(int, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CreateIncoming) : "memory");
}
__attribute__((naked, noipa)) void VoiceMixTable::Route(VoiceMixTableState*, const char*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&RouteIncoming) : "memory");
}
__attribute__((naked, noipa)) void* VoiceMixTable::Edit(VoiceMixTableState*, const char*, int) {
    // EDX is a private discriminator; EAX remains the pointer result.
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "testl %%edx,%%edx\n\tjnz 1f\n\tret\n1:\tjmp %c[copy]"
        : : [body] "i"(&EditIncoming), [copy] "i"(&str::bytes::CopyPadded) : "cc", "memory");
}
} // namespace nfs::net
NFS_BIND_CODE(0x00867060, nfs::net::VoiceMixTable::Create);
NFS_DIAGNOSTIC_CODE(0x00867060, nfs::net::VoiceMixTable::Create);
NFS_BIND_CODE(0x008670b0, nfs::net::VoiceMixTable::Route);
NFS_DIAGNOSTIC_CODE(0x008670b0, nfs::net::VoiceMixTable::Route);
NFS_BIND_CODE(0x00867150, nfs::net::VoiceMixTable::Edit);
NFS_DIAGNOSTIC_CODE(0x00867150, nfs::net::VoiceMixTable::Edit);
