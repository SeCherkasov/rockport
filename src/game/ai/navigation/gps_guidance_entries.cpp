#include "game/ai/legacy/gps.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {
namespace {
__attribute__((noipa, force_align_arg_pointer))
unsigned char EngageGps(Gps* gps, volatile GpsEngageArguments* arguments) {
    return gps->EngageIncoming(arguments);
}
}  // namespace

__attribute__((naked)) unsigned char NFS_THISCALL EngageGpsEntry(void*, void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&EngageGps));
    __builtin_unreachable();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0042c6c0, nfs::ai::EngageGpsEntry);
NFS_DIAGNOSTIC_CODE(0x0042c6c0, nfs::ai::EngageGpsEntry);
