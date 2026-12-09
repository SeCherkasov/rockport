#include "game/ai/legacy/gps.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {
namespace {
__attribute__((noipa, force_align_arg_pointer))
void UpdateGps(Gps* gps, volatile unsigned* elapsedWord) {
    gps->UpdateIncoming(elapsedWord);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned char NotifyGps(void* task, const volatile unsigned* arguments) {
    auto* const gps = reinterpret_cast<Gps*>(reinterpret_cast<unsigned>(task) - 8u);
    return gps->OnTaskIncoming(arguments);
}
}  // namespace

__attribute__((naked)) void NFS_THISCALL UpdateGpsEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&UpdateGps));
    __builtin_unreachable();
}
__attribute__((naked)) unsigned char NFS_THISCALL GpsTaskEntry(void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&NotifyGps));
    __builtin_unreachable();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0042c390, nfs::ai::UpdateGpsEntry);
NFS_DIAGNOSTIC_CODE(0x0042c390, nfs::ai::UpdateGpsEntry);
NFS_BIND_CODE(0x0042fbb0, nfs::ai::GpsTaskEntry);
NFS_DIAGNOSTIC_CODE(0x0042fbb0, nfs::ai::GpsTaskEntry);
