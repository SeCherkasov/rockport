#include "game/frontend/career/rival_career_flow.h"

#include "core/hook.h"

namespace nfs::frontend {
extern "C" RivalCareerFlow* __attribute__((noipa, force_align_arg_pointer))
RivalFlowCreateBody(volatile unsigned* allocationSize) {
    return RivalCareerFlow::CreateBorrowed(allocationSize);
}
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
RivalFlowReleaseBody(unsigned incomingReply, volatile unsigned* deleteFlag) {
    const unsigned reply = RivalCareerFlow::ReleaseBorrowed(incomingReply, deleteFlag);
    RivalCareerFlow::ClearShared();
    return reply;
}
extern "C" void __attribute__((noipa, force_align_arg_pointer))
RivalFlowDeleteBody(RivalCareerFlow* self, unsigned earlyFlags, volatile unsigned* allocation) {
    self->DeleteBorrowed(earlyFlags, allocation);
}

// Borrow only the named native homes. Additional helper frames and provider
// call-return aliases are private, not promises of native stack identity.
RivalCareerFlow* __attribute__((naked, noipa)) RivalCareerFlow::CreateShared() {
    asm volatile(
        "subl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret\n\t"
        :: [body] "i"(&RivalFlowCreateBody) : "memory");
}
unsigned __attribute__((naked, noipa)) RivalCareerFlow::ReleaseShared() {
    asm volatile(
        "subl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%esp, %%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret\n\t"
        :: [body] "i"(&RivalFlowReleaseBody) : "memory");
}
unsigned NFS_THISCALL __attribute__((naked, noipa))
RivalCareerFlow::Seek(RivalCareerFlow*, unsigned) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tdecl %%eax\n\tmovl %%eax, 4(%%ecx)\n\t"
        "call %P[advance]\n\tret $4\n\t"
        :: [advance] "i"(&RivalCareerFlow::Advance) : "memory");
}
RivalCareerFlow* NFS_THISCALL __attribute__((naked, noipa))
RivalCareerFlow::Delete(RivalCareerFlow*, unsigned) {
    asm volatile(
        // Native tests the original flag byte before saving ESI or restoring
        // the table. Hold that byte across all following publications.
        "movzbl 4(%%esp), %%edx\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        "movl %%ecx, %%esi\n\tsubl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "movl %%esi, %%eax\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore %%esi\n\tret $4\n\t"
        :: [body] "i"(&RivalFlowDeleteBody) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051f690, nfs::frontend::RivalCareerFlow::CreateShared);
NFS_DIAGNOSTIC_CODE(0x0051f690, nfs::frontend::RivalCareerFlow::CreateShared);
NFS_BIND_CODE(0x00511a70, nfs::frontend::RivalCareerFlow::ReleaseShared);
NFS_DIAGNOSTIC_CODE(0x00511a70, nfs::frontend::RivalCareerFlow::ReleaseShared);
NFS_BIND_CODE(0x005485f0, nfs::frontend::RivalCareerFlow::Seek);
NFS_DIAGNOSTIC_CODE(0x005485f0, nfs::frontend::RivalCareerFlow::Seek);
NFS_BIND_CODE(0x00511ab0, nfs::frontend::RivalCareerFlow::Delete);
NFS_DIAGNOSTIC_CODE(0x00511ab0, nfs::frontend::RivalCareerFlow::Delete);
