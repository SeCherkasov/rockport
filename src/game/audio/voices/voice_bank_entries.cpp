#include "game/audio/voices/voice_bank.h"
#include "core/hook.h"
namespace nfs::audio {
VoiceBank* ConstructVoiceBankArguments(VoiceBank* self,volatile unsigned* words) { return self->Construct(words); }
__attribute__((naked,noipa))
VoiceBank* NFS_THISCALL ConstructVoiceBank_82a5f0(VoiceBank*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&ConstructVoiceBankArguments) : "memory");
}
void DestroyVoiceBankArguments(VoiceBank* self) { self->Destroy(); }
__attribute__((naked,noipa))
void NFS_THISCALL DestroyVoiceBank_82b790(VoiceBank*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&DestroyVoiceBankArguments) : "memory");
}
VoiceBank* DeleteVoiceBankArguments(VoiceBank* self,volatile unsigned* words) { return self->Delete(words); }
__attribute__((naked,noipa))
VoiceBank* NFS_THISCALL DeleteVoiceBank_82b930(VoiceBank*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&DeleteVoiceBankArguments) : "memory");
}
int QueueVoiceBankEntryArguments(VoiceBank* self,volatile unsigned* words) { return self->Queue(words); }
__attribute__((naked,noipa))
int NFS_THISCALL QueueVoiceBankEntry_82a680(VoiceBank*,unsigned,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
      : : [body] "i"(&QueueVoiceBankEntryArguments) : "memory");
}
int TakeVoiceBankEntryArguments(VoiceBank* self,volatile unsigned* words) { return self->Take(words); }
__attribute__((naked,noipa))
int NFS_THISCALL TakeVoiceBankEntry_82a6e0(VoiceBank*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&TakeVoiceBankEntryArguments) : "memory");
}
int RebuildVoiceBankArguments(VoiceBank* self) { return self->RebuildCounters(); }
__attribute__((naked,noipa))
int NFS_THISCALL RebuildVoiceBank_82a720(VoiceBank*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&RebuildVoiceBankArguments) : "memory");
}
int SetVoiceBankLevelArguments(VoiceBank* self,volatile unsigned* words) { return self->SetLevel(words); }
__attribute__((naked,noipa))
int NFS_THISCALL SetVoiceBankLevel_82a8c0(VoiceBank*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&SetVoiceBankLevelArguments) : "memory");
}
int SetVoiceBankPositionArguments(VoiceBank* self,volatile unsigned* words) { return self->SetPosition(words); }
__attribute__((naked,noipa))
int NFS_THISCALL SetVoiceBankPosition_82a920(VoiceBank*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&SetVoiceBankPositionArguments) : "memory");
}
int ConfigureVoiceBankArguments(VoiceBank* self,volatile unsigned* words) { return self->Configure(words); }
__attribute__((naked,noipa))
int NFS_THISCALL ConfigureVoiceBank_82a960(VoiceBank*,unsigned,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
      : : [body] "i"(&ConfigureVoiceBankArguments) : "memory");
}
int SetVoiceBankGroupLevelArguments(VoiceBank* self,volatile unsigned* words) { return self->SetGroupLevel(words); }
__attribute__((naked,noipa))
int NFS_THISCALL SetVoiceBankGroupLevel_82a9a0(VoiceBank*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&SetVoiceBankGroupLevelArguments) : "memory");
}
int SetVoiceBankRateArguments(VoiceBank* self,volatile unsigned* words) { return self->SetRate(words); }
__attribute__((naked,noipa))
int NFS_THISCALL SetVoiceBankRate_82aa00(VoiceBank*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&SetVoiceBankRateArguments) : "memory");
}
int VoiceBankStreamStatusArguments(VoiceBank* self,volatile unsigned* words) { return self->StreamStatus(words); }
__attribute__((naked,noipa))
int NFS_THISCALL VoiceBankStreamStatus_82aa60(VoiceBank*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&VoiceBankStreamStatusArguments) : "memory");
}
int StartVoiceBankArguments(VoiceBank* self,volatile unsigned* words) { return self->Start(words); }
__attribute__((naked,noipa))
int NFS_THISCALL StartVoiceBank_82aa80(VoiceBank*,unsigned,unsigned,unsigned,unsigned,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20"
      : : [body] "i"(&StartVoiceBankArguments) : "memory");
}
int CloseVoiceBankArguments(VoiceBank* self) { return self->Close(); }
__attribute__((naked,noipa))
int NFS_THISCALL CloseVoiceBank_82ab80(VoiceBank*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&CloseVoiceBankArguments) : "memory");
}
int ApplyVoiceBankEntryArguments(VoiceBank* self,volatile unsigned* words) { return self->Apply(words); }
__attribute__((naked,noipa))
int NFS_THISCALL ApplyVoiceBankEntry_82abc0(VoiceBank*,unsigned,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
      : : [body] "i"(&ApplyVoiceBankEntryArguments) : "memory");
}
int HasVoiceBankEntryArguments(VoiceBank* self,volatile unsigned* words) { return self->HasEntry(words); }
__attribute__((naked,noipa))
int NFS_THISCALL HasVoiceBankEntry_82ac00(VoiceBank*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&HasVoiceBankEntryArguments) : "memory");
}
VoiceBankEntry* FindVoiceBankEntryArguments(VoiceBank* self,volatile unsigned* words) { return self->Find(words); }
__attribute__((naked,noipa))
VoiceBankEntry* NFS_THISCALL FindVoiceBankEntry_82ac20(VoiceBank*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&FindVoiceBankEntryArguments) : "memory");
}
VoiceBankEntry* FindFreeVoiceBankEntryArguments(VoiceBank* self) { return self->FindFree(); }
__attribute__((naked,noipa))
VoiceBankEntry* NFS_THISCALL FindFreeVoiceBankEntry_82ac70(VoiceBank*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&FindFreeVoiceBankEntryArguments) : "memory");
}
int DropVoiceBankEntryArguments(VoiceBank* self,volatile unsigned* words) { return self->Drop(words); }
__attribute__((naked,noipa))
int NFS_THISCALL DropVoiceBankEntry_82acb0(VoiceBank*,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&DropVoiceBankEntryArguments) : "memory");
}
int RebufferVoiceBankEntryArguments(VoiceBank* self,volatile unsigned* words) { return self->Rebuffer(words); }
__attribute__((naked,noipa))
int NFS_THISCALL RebufferVoiceBankEntry_82ad20(VoiceBank*,unsigned,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
      : : [body] "i"(&RebufferVoiceBankEntryArguments) : "memory");
}
int CreateVoiceBankArguments(volatile unsigned* words) { return VoiceBank::Create(words); }
__attribute__((naked,noipa))
int NFS_STDCALL CreateVoiceBank_82b750(void**,unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
      : : [body] "i"(&CreateVoiceBankArguments) : "memory");
}
}
NFS_BIND_CODE(0x0082a5f0,nfs::audio::ConstructVoiceBank_82a5f0);
NFS_DIAGNOSTIC_CODE(0x0082a5f0,nfs::audio::ConstructVoiceBank_82a5f0);
NFS_BIND_CODE(0x0082b790,nfs::audio::DestroyVoiceBank_82b790);
NFS_DIAGNOSTIC_CODE(0x0082b790,nfs::audio::DestroyVoiceBank_82b790);
NFS_BIND_CODE(0x0082b930,nfs::audio::DeleteVoiceBank_82b930);
NFS_DIAGNOSTIC_CODE(0x0082b930,nfs::audio::DeleteVoiceBank_82b930);
NFS_BIND_CODE(0x0082a680,nfs::audio::QueueVoiceBankEntry_82a680);
NFS_DIAGNOSTIC_CODE(0x0082a680,nfs::audio::QueueVoiceBankEntry_82a680);
NFS_BIND_CODE(0x0082a6e0,nfs::audio::TakeVoiceBankEntry_82a6e0);
NFS_DIAGNOSTIC_CODE(0x0082a6e0,nfs::audio::TakeVoiceBankEntry_82a6e0);
NFS_BIND_CODE(0x0082a720,nfs::audio::RebuildVoiceBank_82a720);
NFS_DIAGNOSTIC_CODE(0x0082a720,nfs::audio::RebuildVoiceBank_82a720);
NFS_BIND_CODE(0x0082a8c0,nfs::audio::SetVoiceBankLevel_82a8c0);
NFS_DIAGNOSTIC_CODE(0x0082a8c0,nfs::audio::SetVoiceBankLevel_82a8c0);
NFS_BIND_CODE(0x0082a920,nfs::audio::SetVoiceBankPosition_82a920);
NFS_DIAGNOSTIC_CODE(0x0082a920,nfs::audio::SetVoiceBankPosition_82a920);
NFS_BIND_CODE(0x0082a960,nfs::audio::ConfigureVoiceBank_82a960);
NFS_DIAGNOSTIC_CODE(0x0082a960,nfs::audio::ConfigureVoiceBank_82a960);
NFS_BIND_CODE(0x0082a9a0,nfs::audio::SetVoiceBankGroupLevel_82a9a0);
NFS_DIAGNOSTIC_CODE(0x0082a9a0,nfs::audio::SetVoiceBankGroupLevel_82a9a0);
NFS_BIND_CODE(0x0082aa00,nfs::audio::SetVoiceBankRate_82aa00);
NFS_DIAGNOSTIC_CODE(0x0082aa00,nfs::audio::SetVoiceBankRate_82aa00);
NFS_BIND_CODE(0x0082aa60,nfs::audio::VoiceBankStreamStatus_82aa60);
NFS_DIAGNOSTIC_CODE(0x0082aa60,nfs::audio::VoiceBankStreamStatus_82aa60);
NFS_BIND_CODE(0x0082aa80,nfs::audio::StartVoiceBank_82aa80);
NFS_DIAGNOSTIC_CODE(0x0082aa80,nfs::audio::StartVoiceBank_82aa80);
NFS_BIND_CODE(0x0082ab80,nfs::audio::CloseVoiceBank_82ab80);
NFS_DIAGNOSTIC_CODE(0x0082ab80,nfs::audio::CloseVoiceBank_82ab80);
NFS_BIND_CODE(0x0082abc0,nfs::audio::ApplyVoiceBankEntry_82abc0);
NFS_DIAGNOSTIC_CODE(0x0082abc0,nfs::audio::ApplyVoiceBankEntry_82abc0);
NFS_BIND_CODE(0x0082ac00,nfs::audio::HasVoiceBankEntry_82ac00);
NFS_DIAGNOSTIC_CODE(0x0082ac00,nfs::audio::HasVoiceBankEntry_82ac00);
NFS_BIND_CODE(0x0082ac20,nfs::audio::FindVoiceBankEntry_82ac20);
NFS_DIAGNOSTIC_CODE(0x0082ac20,nfs::audio::FindVoiceBankEntry_82ac20);
NFS_BIND_CODE(0x0082ac70,nfs::audio::FindFreeVoiceBankEntry_82ac70);
NFS_DIAGNOSTIC_CODE(0x0082ac70,nfs::audio::FindFreeVoiceBankEntry_82ac70);
NFS_BIND_CODE(0x0082acb0,nfs::audio::DropVoiceBankEntry_82acb0);
NFS_DIAGNOSTIC_CODE(0x0082acb0,nfs::audio::DropVoiceBankEntry_82acb0);
NFS_BIND_CODE(0x0082ad20,nfs::audio::RebufferVoiceBankEntry_82ad20);
NFS_DIAGNOSTIC_CODE(0x0082ad20,nfs::audio::RebufferVoiceBankEntry_82ad20);
NFS_BIND_CODE(0x0082b750,nfs::audio::CreateVoiceBank_82b750);
NFS_DIAGNOSTIC_CODE(0x0082b750,nfs::audio::CreateVoiceBank_82b750);
