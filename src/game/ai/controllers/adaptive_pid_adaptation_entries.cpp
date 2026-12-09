#include "game/ai/controllers/adaptive_pid.h"
#include "game/ai/controllers/simple_adaptive_pid.h"
#include "core/hook.h"

namespace nfs::ai {
namespace {
__attribute__((noipa, force_align_arg_pointer))
long double Response(AdaptivePidController* self, volatile unsigned* packet, volatile unsigned* weight) {
    return self->ResponseTerm(packet, *weight);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned Adapt(AdaptivePidController* self, volatile unsigned* packet,
               AdaptivePidController::AdaptScratch* scratch) {
    return self->Adapt(packet, *scratch);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned Span(AdaptivePidController* self, const volatile unsigned* packet) {
    return self->AdaptSpan(packet);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned Track(SimpleAdaptivePidController* self, volatile unsigned* packet, volatile unsigned* error) {
    return self->Track(packet, *error);
}
}  // namespace

__attribute__((naked)) long double NFS_THISCALL AdaptivePidResponseEntry(
    AdaptivePidController*, unsigned, unsigned, unsigned) {
    // Native PUSH ECX owns the original entry S-4 scratch cell.
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 8(%%esp),%%eax\n\tmov %%esp,%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $12" : : "i"(&Response));
    __builtin_unreachable();
}
__attribute__((naked)) unsigned NFS_THISCALL AdaptivePidAdaptEntry(
    AdaptivePidController*, unsigned, unsigned, unsigned) {
    // Native SUB ESP,8 reserves rate at S-8 and rounded gain at S-4.
    asm volatile("sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "lea 12(%%esp),%%eax\n\tmov %%esp,%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12" : : "i"(&Adapt));
    __builtin_unreachable();
}
__attribute__((naked)) unsigned NFS_THISCALL AdaptivePidSpanEntry(
    AdaptivePidController*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16" : : "i"(&Span));
    __builtin_unreachable();
}
__attribute__((naked)) unsigned NFS_THISCALL SimplePidTrackEntry(
    SimpleAdaptivePidController*, unsigned, unsigned, unsigned, unsigned, unsigned) {
    // Native PUSH ECX owns the original entry S-4 scratch cell.
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 8(%%esp),%%eax\n\tmov %%esp,%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 12(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $20" : : "i"(&Track));
    __builtin_unreachable();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00417ee0, nfs::ai::AdaptivePidResponseEntry);
NFS_DIAGNOSTIC_CODE(0x00417ee0, nfs::ai::AdaptivePidResponseEntry);
NFS_BIND_CODE(0x00423580, nfs::ai::AdaptivePidAdaptEntry);
NFS_DIAGNOSTIC_CODE(0x00423580, nfs::ai::AdaptivePidAdaptEntry);
NFS_BIND_CODE(0x00423730, nfs::ai::AdaptivePidSpanEntry);
NFS_DIAGNOSTIC_CODE(0x00423730, nfs::ai::AdaptivePidSpanEntry);
NFS_BIND_CODE(0x004236b0, nfs::ai::SimplePidTrackEntry);
NFS_DIAGNOSTIC_CODE(0x004236b0, nfs::ai::SimplePidTrackEntry);
