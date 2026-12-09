#include "game/audio/voices/voice_description.h"
#include "core/hook.h"
namespace nfs::audio {
void* Construct_82a280Arguments(void* raw) { auto* self=static_cast<VoiceDescription*>(raw); return self->Construct(); }
__attribute__((naked,noipa))
void* NFS_THISCALL Construct_82a280(void*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&Construct_82a280Arguments) : "memory");
}
unsigned Destruct_82a2d0Arguments(void* raw) { auto* self=static_cast<VoiceDescription*>(raw); return self->Destroy(); }
__attribute__((naked,noipa))
void NFS_THISCALL Destruct_82a2d0(void*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&Destruct_82a2d0Arguments) : "memory");
}
void* Destroy_82b8c0Arguments(void* raw,volatile unsigned* words) { auto* self=static_cast<VoiceDescription*>(raw); return self->Delete(words); }
__attribute__((naked,noipa))
void* NFS_THISCALL Destroy_82b8c0(void*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&Destroy_82b8c0Arguments) : "memory");
}
int Describe_82a310Arguments(void* raw,volatile unsigned* words) { auto* self=static_cast<VoiceDescription*>(raw); return self->Describe(words); }
__attribute__((naked,noipa))
int NFS_THISCALL Describe_82a310(void*,void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&Describe_82a310Arguments) : "memory");
}
unsigned Update_82a420Arguments(void* raw) { auto* self=static_cast<VoiceDescription*>(raw); return self->Update(); }
__attribute__((naked,noipa))
unsigned NFS_THISCALL Update_82a420(void*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&Update_82a420Arguments) : "memory");
}
unsigned LoadWord_82a2f0Arguments(void* raw) { auto* self=static_cast<VoiceDescription*>(raw); return self->HeaderLevel(); }
__attribute__((naked,noipa))
unsigned NFS_THISCALL LoadWord_82a2f0(void*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&LoadWord_82a2f0Arguments) : "memory");
}
unsigned LoadWord_82a300Arguments(void* raw) { auto* self=static_cast<VoiceDescription*>(raw); return self->HeaderPosition(); }
__attribute__((naked,noipa))
unsigned NFS_THISCALL LoadWord_82a300(void*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&LoadWord_82a300Arguments) : "memory");
}
int CheckChannel_82a460Arguments(void* raw,volatile unsigned* words) { auto* self=static_cast<VoiceDescription*>(raw); return self->CheckChannel(static_cast<int>(words[0])); }
__attribute__((naked,noipa))
int NFS_THISCALL CheckChannel_82a460(void*,int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&CheckChannel_82a460Arguments) : "memory");
}
int Check_82a4c0Arguments(void* raw,volatile unsigned* words) { auto* self=static_cast<VoiceDescription*>(raw); return self->CheckGroupLevel(static_cast<int>(words[0])); }
__attribute__((naked,noipa))
int NFS_THISCALL Check_82a4c0(void*,int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&Check_82a4c0Arguments) : "memory");
}
int CheckSize_82a500Arguments(void* raw,volatile unsigned* words) { auto* self=static_cast<VoiceDescription*>(raw); return self->CheckRate(static_cast<int>(words[0])); }
__attribute__((naked,noipa))
int NFS_THISCALL CheckSize_82a500(void*,int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&CheckSize_82a500Arguments) : "memory");
}
unsigned StoreQuad_82a550Arguments(void* raw,volatile unsigned* words) { auto* self=static_cast<VoiceDescription*>(raw); return self->SetSettings(reinterpret_cast<const volatile unsigned*>(words[0])); }
__attribute__((naked,noipa))
void NFS_THISCALL StoreQuad_82a550(void*,const unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&StoreQuad_82a550Arguments) : "memory");
}
int ResetLevel_82a580Arguments(void* raw,volatile unsigned* words) { auto* self=static_cast<VoiceDescription*>(raw); return self->ResetLevel(words); }
__attribute__((naked,noipa))
int NFS_THISCALL ResetLevel_82a580(void*,int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&ResetLevel_82a580Arguments) : "memory");
}
}
NFS_BIND_CODE(0x0082a280,nfs::audio::Construct_82a280);
NFS_DIAGNOSTIC_CODE(0x0082a280,nfs::audio::Construct_82a280);
NFS_BIND_CODE(0x0082a2d0,nfs::audio::Destruct_82a2d0);
NFS_DIAGNOSTIC_CODE(0x0082a2d0,nfs::audio::Destruct_82a2d0);
NFS_BIND_CODE(0x0082a2f0,nfs::audio::LoadWord_82a2f0);
NFS_DIAGNOSTIC_CODE(0x0082a2f0,nfs::audio::LoadWord_82a2f0);
NFS_BIND_CODE(0x0082a300,nfs::audio::LoadWord_82a300);
NFS_DIAGNOSTIC_CODE(0x0082a300,nfs::audio::LoadWord_82a300);
NFS_BIND_CODE(0x0082a310,nfs::audio::Describe_82a310);
NFS_DIAGNOSTIC_CODE(0x0082a310,nfs::audio::Describe_82a310);
NFS_BIND_CODE(0x0082a420,nfs::audio::Update_82a420);
NFS_DIAGNOSTIC_CODE(0x0082a420,nfs::audio::Update_82a420);
NFS_BIND_CODE(0x0082a460,nfs::audio::CheckChannel_82a460);
NFS_DIAGNOSTIC_CODE(0x0082a460,nfs::audio::CheckChannel_82a460);
NFS_BIND_CODE(0x0082a4c0,nfs::audio::Check_82a4c0);
NFS_DIAGNOSTIC_CODE(0x0082a4c0,nfs::audio::Check_82a4c0);
NFS_BIND_CODE(0x0082a500,nfs::audio::CheckSize_82a500);
NFS_DIAGNOSTIC_CODE(0x0082a500,nfs::audio::CheckSize_82a500);
NFS_BIND_CODE(0x0082a550,nfs::audio::StoreQuad_82a550);
NFS_DIAGNOSTIC_CODE(0x0082a550,nfs::audio::StoreQuad_82a550);
NFS_BIND_CODE(0x0082a580,nfs::audio::ResetLevel_82a580);
NFS_DIAGNOSTIC_CODE(0x0082a580,nfs::audio::ResetLevel_82a580);
NFS_BIND_CODE(0x0082b8c0,nfs::audio::Destroy_82b8c0);
NFS_DIAGNOSTIC_CODE(0x0082b8c0,nfs::audio::Destroy_82b8c0);
