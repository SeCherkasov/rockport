#include "game/audio/speech/speech_cache_owner.h"

namespace nfs::audio {
void* CacheArguments_Delete(SpeechCache* self, volatile unsigned* words) {
    return self->Delete(*words);
}
__attribute__((naked, noipa))
void* NFS_THISCALL Delete_711d10(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&CacheArguments_Delete) : "memory");
}

void CacheArguments_Initialize(SpeechCache* self, volatile unsigned* words) {
    self->Initialize(*words);
}
__attribute__((naked, noipa))
void NFS_THISCALL InitCache_70f500(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&CacheArguments_Initialize) : "memory");
}

void* CacheArguments_Allocate(SpeechCache* self, volatile unsigned* words) {
    return self->Allocate(*words);
}
__attribute__((naked, noipa))
void* NFS_THISCALL Alloc_709f00(void*, int, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&CacheArguments_Allocate) : "memory");
}

void* CacheArguments_MakeEntry(SpeechCache* self, volatile unsigned* words) {
    return self->MakeEntry(words);
}
__attribute__((naked, noipa))
void* NFS_THISCALL MakeEntry_70e880(void*, const void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&CacheArguments_MakeEntry) : "memory");
}

void* CacheArguments_Fetch(SpeechCache* self, volatile unsigned* words) {
    return self->Fetch(words);
}
__attribute__((naked, noipa))
void* NFS_THISCALL Fetch_70f610(void*, void*, const unsigned*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&CacheArguments_Fetch) : "memory");
}

void* CacheArguments_Load(SpeechCache* self, volatile unsigned* words) {
    return self->Load(words);
}
__attribute__((naked, noipa))
void* NFS_THISCALL Load_70f6d0(void*, void*, const unsigned*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&CacheArguments_Load) : "memory");
}

void* NFS_THISCALL Construct_70d1a0(void* self) { return static_cast<SpeechCache*>(self)->Construct(); }
void NFS_THISCALL Destruct_7100b0(void* self) { static_cast<SpeechCache*>(self)->Destroy(); }
void NFS_THISCALL ReleaseBucketTable_70ffa0(void* self) { static_cast<SpeechCache*>(self)->Shutdown(); }
}

NFS_BIND_CODE(0x0070d1a0, nfs::audio::Construct_70d1a0);
NFS_DIAGNOSTIC_CODE(0x0070d1a0, nfs::audio::Construct_70d1a0);
NFS_BIND_CODE(0x007100b0, nfs::audio::Destruct_7100b0);
NFS_DIAGNOSTIC_CODE(0x007100b0, nfs::audio::Destruct_7100b0);
NFS_BIND_CODE(0x00711d10, nfs::audio::Delete_711d10);
NFS_DIAGNOSTIC_CODE(0x00711d10, nfs::audio::Delete_711d10);
NFS_BIND_CODE(0x0070ffa0, nfs::audio::ReleaseBucketTable_70ffa0);
NFS_DIAGNOSTIC_CODE(0x0070ffa0, nfs::audio::ReleaseBucketTable_70ffa0);
NFS_BIND_CODE(0x0070f500, nfs::audio::InitCache_70f500);
NFS_DIAGNOSTIC_CODE(0x0070f500, nfs::audio::InitCache_70f500);
NFS_BIND_CODE(0x00709f00, nfs::audio::Alloc_709f00);
NFS_DIAGNOSTIC_CODE(0x00709f00, nfs::audio::Alloc_709f00);
NFS_BIND_CODE(0x0070e880, nfs::audio::MakeEntry_70e880);
NFS_DIAGNOSTIC_CODE(0x0070e880, nfs::audio::MakeEntry_70e880);
NFS_BIND_CODE(0x0070f610, nfs::audio::Fetch_70f610);
NFS_DIAGNOSTIC_CODE(0x0070f610, nfs::audio::Fetch_70f610);
NFS_BIND_CODE(0x0070f6d0, nfs::audio::Load_70f6d0);
NFS_DIAGNOSTIC_CODE(0x0070f6d0, nfs::audio::Load_70f6d0);
