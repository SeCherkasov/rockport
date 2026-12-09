#include "game/ai/pursuit/pursuit_speed_history.h"
#include "core/hook.h"

namespace nfs::ai {
namespace {
__attribute__((noipa, force_align_arg_pointer))
unsigned Record(PursuitSpeedHistory* history, const volatile unsigned* packet) {
    return history->RecordDue(packet[0], packet[1]);
}
__attribute__((noipa, force_align_arg_pointer))
long double Sample(const PursuitSpeedHistory* history, const volatile unsigned* back) {
    return history->SampleBack(*back);
}
}  // namespace

__attribute__((naked)) unsigned NFS_THISCALL PursuitHistoryRecordEntry(
    PursuitSpeedHistory*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8" : : "i"(&Record));
    __builtin_unreachable();
}
__attribute__((naked)) long double NFS_THISCALL PursuitHistorySampleEntry(
    const PursuitSpeedHistory*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" : : "i"(&Sample));
    __builtin_unreachable();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0041cf40, nfs::ai::PursuitHistoryRecordEntry);
NFS_DIAGNOSTIC_CODE(0x0041cf40, nfs::ai::PursuitHistoryRecordEntry);
NFS_BIND_CODE(0x0041d130, nfs::ai::PursuitHistorySampleEntry);
NFS_DIAGNOSTIC_CODE(0x0041d130, nfs::ai::PursuitHistorySampleEntry);
