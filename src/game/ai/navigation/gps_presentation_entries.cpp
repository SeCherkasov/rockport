#include "game/ai/legacy/gps.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {
namespace {
__attribute__((noipa, force_align_arg_pointer))
void PublishArrow(Gps* gps, void* volatile* viewCell) {
    gps->PublishArrowIncoming(viewCell);
}
}  // namespace

__attribute__((naked)) void NFS_THISCALL GpsArrowEntry(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&PublishArrow));
    __builtin_unreachable();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0041a7d0, nfs::ai::GpsArrowEntry);
NFS_DIAGNOSTIC_CODE(0x0041a7d0, nfs::ai::GpsArrowEntry);
