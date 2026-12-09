#include "game/audio/voices/sample_wrapper.h"
#include "core/hook.h"
namespace nfs::audio {
void PlaySampleArguments(SampleWrapper* self, volatile unsigned* word) { self->Play(*word); }
void UpdateSampleArguments(SampleWrapper* self, volatile unsigned* word) { self->Update(*word); }
SampleWrapper* DeleteSampleArguments(SampleWrapper* self, volatile unsigned* word) { return self->Delete(*word); }
int PruneSampleArguments(volatile unsigned* words) { return SampleWrapper::Prune(words); }

#define SAMPLE_ONE_FRONT(Name, Return, Argument, Body) \
__attribute__((naked, noipa)) Return NFS_THISCALL Name(SampleWrapper*, Argument) { \
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
       "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t" \
       "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" \
       : : [body] "i"(&Body) : "memory"); \
}
SAMPLE_ONE_FRONT(PlaySample_4c7a00, void, SampleSettings*, PlaySampleArguments)
SAMPLE_ONE_FRONT(UpdateSample_4cac10, void, const void*, UpdateSampleArguments)
SAMPLE_ONE_FRONT(DeleteSample_4cce20, SampleWrapper*, unsigned, DeleteSampleArguments)
#undef SAMPLE_ONE_FRONT
void NFS_THISCALL DestroySample_4cab80(SampleWrapper* self) { self->Destroy(); }
void NFS_THISCALL DestructSample_4cc6b0(SampleWrapper* self) { self->Destruct(); }
__attribute__((naked, noipa)) int PruneSamples_4cece0(int, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
      "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&PruneSampleArguments) : "memory");
}
}
NFS_BIND_CODE(0x004c7a00, nfs::audio::PlaySample_4c7a00);
NFS_DIAGNOSTIC_CODE(0x004c7a00, nfs::audio::PlaySample_4c7a00);
NFS_BIND_CODE(0x004cab80, nfs::audio::DestroySample_4cab80);
NFS_DIAGNOSTIC_CODE(0x004cab80, nfs::audio::DestroySample_4cab80);
NFS_BIND_CODE(0x004cac10, nfs::audio::UpdateSample_4cac10);
NFS_DIAGNOSTIC_CODE(0x004cac10, nfs::audio::UpdateSample_4cac10);
NFS_BIND_CODE(0x004cc6b0, nfs::audio::DestructSample_4cc6b0);
NFS_DIAGNOSTIC_CODE(0x004cc6b0, nfs::audio::DestructSample_4cc6b0);
NFS_BIND_CODE(0x004cce20, nfs::audio::DeleteSample_4cce20);
NFS_DIAGNOSTIC_CODE(0x004cce20, nfs::audio::DeleteSample_4cce20);
NFS_BIND_CODE(0x004cece0, nfs::audio::PruneSamples_4cece0);
NFS_DIAGNOSTIC_CODE(0x004cece0, nfs::audio::PruneSamples_4cece0);
