#include "game/audio/nis/nis_sound_service.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio {
void* NFS_STDCALL Lookup_4aeaa0(unsigned);
void NFS_THISCALL Done_4e0850(void*);
// The native routine never reads self. Its guard arms preserve live ECX;
// the active arm lends the registered object to the existing completion.
__attribute__((naked,noipa)) unsigned NFS_THISCALL NISSoundService::FinishPlayback(void*) {
    asm volatile("movl " NFS_ASM_AT(data_008F86F8, +0x0, 0x008f86f8) ",%%eax\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "movl " NFS_ASM_AT(data_008F86FC, +0x0, 0x008f86fc) ",%%eax\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "pushl $0x40000050\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[lookup]\n\t"
        ".cfi_adjust_cfa_offset -4\n\tmov %%eax,%%ecx\n\tjmp %P[finish]\n\t1: ret"
        : : [lookup] "i"(&Lookup_4aeaa0), [finish] "i"(&Done_4e0850) : "memory");
}
}
NFS_BIND_CODE(0x004b8d80, nfs::audio::NISSoundService::FinishPlayback);
NFS_DIAGNOSTIC_CODE(0x004b8d80, nfs::audio::NISSoundService::FinishPlayback);
