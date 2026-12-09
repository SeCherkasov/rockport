#include "game/audio/voices/stitch_wrapper.h"
#include "core/hook.h"

namespace nfs::audio {

void* ConstructStitchArguments(StitchWrapper* self, const volatile unsigned* word) {
    return self->Construct(*word);
}
void PlayStitchArguments(StitchWrapper* self, const volatile unsigned* word) {
    self->Play(*word);
}
void UpdateStitchArguments(StitchWrapper* self, const volatile unsigned* word) {
    self->Update(*word);
}
void* DeleteStitchArguments(StitchWrapper* self, const volatile unsigned* word) {
    return self->Delete(*word);
}
void PlayStitchSettingsArguments(StitchWrapper* self, const volatile unsigned* words) {
    self->PlaySettings(words);
}

__attribute__((naked, noipa))
void* NFS_THISCALL cStichWrapper_cStichWrapper(void*, void*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&ConstructStitchArguments) : "memory");
}

__attribute__((naked, noipa))
void NFS_THISCALL cStichWrapper_Play(void*, const unsigned*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&PlayStitchArguments) : "memory");
}

__attribute__((naked, noipa))
void NFS_THISCALL cStichWrapper_Update(void*, const void*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&UpdateStitchArguments) : "memory");
}

__attribute__((naked, noipa))
void* NFS_THISCALL DeleteStitchWrapper_4ce3a0(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DeleteStitchArguments) : "memory");
}

__attribute__((naked, noipa))
void NFS_THISCALL Play_4cfce0(void*, unsigned, unsigned, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
        : : [body] "i"(&PlayStitchSettingsArguments) : "memory");
}

void NFS_THISCALL ReleaseAll_4cce50(void* self) {
    static_cast<StitchWrapper*>(self)->ReleaseAll();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b0c50, nfs::audio::cStichWrapper_cStichWrapper);
NFS_DIAGNOSTIC_CODE(0x004b0c50, nfs::audio::cStichWrapper_cStichWrapper);
NFS_BIND_CODE(0x004cce50, nfs::audio::ReleaseAll_4cce50);
NFS_DIAGNOSTIC_CODE(0x004cce50, nfs::audio::ReleaseAll_4cce50);
NFS_BIND_CODE(0x004cd570, nfs::audio::cStichWrapper_Update);
NFS_DIAGNOSTIC_CODE(0x004cd570, nfs::audio::cStichWrapper_Update);
NFS_BIND_CODE(0x004ce3a0, nfs::audio::DeleteStitchWrapper_4ce3a0);
NFS_DIAGNOSTIC_CODE(0x004ce3a0, nfs::audio::DeleteStitchWrapper_4ce3a0);
NFS_BIND_CODE(0x004cf520, nfs::audio::cStichWrapper_Play);
NFS_DIAGNOSTIC_CODE(0x004cf520, nfs::audio::cStichWrapper_Play);
NFS_BIND_CODE(0x004cfce0, nfs::audio::Play_4cfce0);
NFS_DIAGNOSTIC_CODE(0x004cfce0, nfs::audio::Play_4cfce0);
