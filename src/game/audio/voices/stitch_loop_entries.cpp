#include "game/audio/voices/stitch_loop.h"
#include "core/hook.h"

namespace nfs::audio {
void* ConstructLoopArguments(StitchLoop* self, const volatile unsigned* words) {
    return self->Construct(*words);
}
void UpdateLoopArguments(StitchLoop* self, const volatile unsigned* words) {
    self->Update(words);
}
void* DeleteLoopArguments(StitchLoop* self, const volatile unsigned* words) {
    return self->Delete(*words);
}
__attribute__((naked, noipa))
void* NFS_THISCALL ConstructStitchLoop_4cfd10(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&ConstructLoopArguments) : "memory");
}
__attribute__((naked, noipa))
void NFS_THISCALL cStitchLoop_Update(void*, const void*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&UpdateLoopArguments) : "memory");
}
__attribute__((naked, noipa))
void* NFS_THISCALL DeleteStitchLoop_4daca0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DeleteLoopArguments) : "memory");
}
void NFS_THISCALL Destroy_4b0e30(void* self) {
    static_cast<StitchLoop*>(self)->Destroy();
}
}
NFS_BIND_CODE(0x004cfd10, nfs::audio::ConstructStitchLoop_4cfd10);
NFS_DIAGNOSTIC_CODE(0x004cfd10, nfs::audio::ConstructStitchLoop_4cfd10);
NFS_BIND_CODE(0x004b0e30, nfs::audio::Destroy_4b0e30);
NFS_DIAGNOSTIC_CODE(0x004b0e30, nfs::audio::Destroy_4b0e30);
NFS_BIND_CODE(0x004cfe20, nfs::audio::cStitchLoop_Update);
NFS_DIAGNOSTIC_CODE(0x004cfe20, nfs::audio::cStitchLoop_Update);
NFS_BIND_CODE(0x004daca0, nfs::audio::DeleteStitchLoop_4daca0);
NFS_DIAGNOSTIC_CODE(0x004daca0, nfs::audio::DeleteStitchLoop_4daca0);
