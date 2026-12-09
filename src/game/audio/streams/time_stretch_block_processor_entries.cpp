#include "game/audio/streams/time_stretch_block_processor.h"
#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::audio {
// These three native entries combine register arguments with mutable stack
// words. Only the ABI fronts use assembly; the block operations are C++.
NFS_TAKES_ECX_EDI_CDECL __attribute__((naked, noipa))
int QuantizeTimeStretchBlock(int, float) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tpop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i"(&TimeStretchBlockProcessor::QuantizeShift) : "memory");
}
NFS_TAKES_ESI_EDI_CDECL __attribute__((naked, noipa))
void SpliceTimeStretchBlock(float**) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [body] "i"(&TimeStretchBlockProcessor::Splice) : "memory");
}
NFS_TAKES_EBX_ESI_CDECL __attribute__((naked, noipa))
int TakeTimeStretchOverlap(int*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [body] "i"(&TimeStretchBlockProcessor::TakeOverlap) : "memory");
}
#define STRETCH_WORK_FRONT(name, parameters, implementation) \
__attribute__((naked, noipa)) int TimeStretchBlockProcessor::name parameters { \
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
        :: [body] "i"(&implementation) : "memory"); \
}
STRETCH_WORK_FRONT(RequiredInput, (TimeStretchStreamState*, int), RequiredInputIncoming)
STRETCH_WORK_FRONT(Fill, (TimeStretchStreamState*, int, float*, unsigned char*), FillIncoming)
#undef STRETCH_WORK_FRONT
} // namespace nfs::audio

NFS_BIND_CODE(0x00825413, nfs::audio::QuantizeTimeStretchBlock);
NFS_DIAGNOSTIC_CODE(0x00825413, nfs::audio::QuantizeTimeStretchBlock);
NFS_BIND_CODE(0x00825509, nfs::audio::SpliceTimeStretchBlock);
NFS_DIAGNOSTIC_CODE(0x00825509, nfs::audio::SpliceTimeStretchBlock);
NFS_BIND_CODE(0x008255f3, nfs::audio::TakeTimeStretchOverlap);
NFS_DIAGNOSTIC_CODE(0x008255f3, nfs::audio::TakeTimeStretchOverlap);
NFS_BIND_CODE(0x00825636, nfs::audio::TimeStretchBlockProcessor::RequiredInput);
NFS_DIAGNOSTIC_CODE(0x00825636, nfs::audio::TimeStretchBlockProcessor::RequiredInput);
NFS_BIND_CODE(0x008256ee, nfs::audio::TimeStretchBlockProcessor::Fill);
NFS_DIAGNOSTIC_CODE(0x008256ee, nfs::audio::TimeStretchBlockProcessor::Fill);
