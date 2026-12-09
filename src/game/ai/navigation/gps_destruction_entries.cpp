#include "game/ai/legacy/gps.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL GpsDestroyEntry(void* gps) {
    static_cast<Gps*>(gps)->Destroy();
}

namespace {
__attribute__((noipa, force_align_arg_pointer))
Gps* ReleaseGpsStorage(Gps* gps, const volatile unsigned char* flags) {
    return Gps::ReleaseStorage(gps, *flags);
}
}  // namespace

__attribute__((naked)) Gps* NFS_THISCALL GpsDeleteEntry(void*, unsigned) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
                 "mov %%ecx,%%esi\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P1\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4"
                 : : "i"(&GpsDestroyEntry), "i"(&ReleaseGpsStorage));
    __builtin_unreachable();
}

__attribute__((naked)) Gps* NFS_THISCALL GpsDeleteFromTaskInterface(void*, unsigned) {
    asm volatile("sub $8,%%ecx\n\tjmp %P0" : : "i"(&GpsDeleteEntry));
    __builtin_unreachable();
}
__attribute__((naked)) Gps* NFS_THISCALL GpsDeleteFromActivityInterface(void*, unsigned) {
    asm volatile("sub $0x2c,%%ecx\n\tjmp %P0" : : "i"(&GpsDeleteEntry));
    __builtin_unreachable();
}
__attribute__((naked)) Gps* NFS_THISCALL GpsDeleteFromListener(void*, unsigned) {
    asm volatile("sub $0x38,%%ecx\n\tjmp %P0" : : "i"(&GpsDeleteEntry));
    __builtin_unreachable();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x004243f0, nfs::ai::GpsDestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004243f0, nfs::ai::GpsDestroyEntry);
NFS_BIND_CODE(0x0042c360, nfs::ai::GpsDeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0042c360, nfs::ai::GpsDeleteEntry);
NFS_BIND_CODE(0x0041a770, nfs::ai::GpsDeleteFromTaskInterface);
NFS_DIAGNOSTIC_CODE(0x0041a770, nfs::ai::GpsDeleteFromTaskInterface);
NFS_BIND_CODE(0x0041a780, nfs::ai::GpsDeleteFromActivityInterface);
NFS_DIAGNOSTIC_CODE(0x0041a780, nfs::ai::GpsDeleteFromActivityInterface);
NFS_BIND_CODE(0x0041a790, nfs::ai::GpsDeleteFromListener);
NFS_DIAGNOSTIC_CODE(0x0041a790, nfs::ai::GpsDeleteFromListener);
