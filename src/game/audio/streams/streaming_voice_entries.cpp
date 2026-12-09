#include "game/audio/streams/streaming_voice.h"
#include "core/hook.h"
namespace nfs::audio {
StreamingVoice* ConstructStreamingArgument(StreamingVoice* self,volatile unsigned* words) { return self->Construct(words); }
__attribute__((naked,noipa))
StreamingVoice* NFS_THISCALL ConstructStreaming_82adb0(StreamingVoice*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&ConstructStreamingArgument) : "memory");
}
void DestroyStreamingArgument(StreamingVoice* self) { self->Destroy(); }
__attribute__((naked,noipa))
void NFS_THISCALL DestroyStreaming_82ae50(StreamingVoice*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&DestroyStreamingArgument) : "memory");
}
StreamingVoice* DeleteStreamingArgument(StreamingVoice* self,volatile unsigned* words) { return self->Delete(words); }
__attribute__((naked,noipa))
StreamingVoice* NFS_THISCALL DeleteStreaming_82b900(StreamingVoice*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&DeleteStreamingArgument) : "memory");
}
int ClaimStreamingArgument(StreamingVoice* self,volatile unsigned* words) { return self->Claim(words); }
__attribute__((naked,noipa))
int NFS_THISCALL ClaimStreaming_82aeb0(StreamingVoice*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
      : : [body] "i"(&ClaimStreamingArgument) : "memory");
}
int ReleaseStreamingPayloadArgument(StreamingVoice* self,volatile unsigned* words) { return self->ReleasePayload(words); }
__attribute__((naked,noipa))
int NFS_THISCALL ReleaseStreamingPayload_82aee0(StreamingVoice*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&ReleaseStreamingPayloadArgument) : "memory");
}
int RescaleStreamingArgument(StreamingVoice* self,volatile unsigned* words) { return self->Rescale(words); }
__attribute__((naked,noipa))
int NFS_THISCALL RescaleStreaming_82af20(StreamingVoice*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&RescaleStreamingArgument) : "memory");
}
int RebuildStreamingCountersArgument(StreamingVoice* self) { return self->RebuildCounters(); }
__attribute__((naked,noipa))
int NFS_THISCALL RebuildStreamingCounters_82b090(StreamingVoice*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&RebuildStreamingCountersArgument) : "memory");
}
int SetStreamingLevelArgument(StreamingVoice* self,volatile unsigned* words) { return self->SetLevel(words); }
__attribute__((naked,noipa))
int NFS_THISCALL SetStreamingLevel_82b290(StreamingVoice*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&SetStreamingLevelArgument) : "memory");
}
int SeekStreamingArgument(StreamingVoice* self,volatile unsigned* words) { return self->Seek(words); }
__attribute__((naked,noipa))
int NFS_THISCALL SeekStreaming_82b2f0(StreamingVoice*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&SeekStreamingArgument) : "memory");
}
int ConfigureStreamingArgument(StreamingVoice* self,volatile unsigned* words) { return self->Configure(words); }
__attribute__((naked,noipa))
int NFS_THISCALL ConfigureStreaming_82b320(StreamingVoice*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
      : : [body] "i"(&ConfigureStreamingArgument) : "memory");
}
unsigned SubmitStreamingArgument(StreamingVoice* self,volatile unsigned* words) { return self->Submit(words); }
__attribute__((naked,noipa))
unsigned NFS_THISCALL SubmitStreaming_82b360(StreamingVoice*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&SubmitStreamingArgument) : "memory");
}
int SetStreamingGroupLevelArgument(StreamingVoice* self,volatile unsigned* words) { return self->SetGroupLevel(words); }
__attribute__((naked,noipa))
int NFS_THISCALL SetStreamingGroupLevel_82b380(StreamingVoice*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&SetStreamingGroupLevelArgument) : "memory");
}
int SetStreamingRateArgument(StreamingVoice* self,volatile unsigned* words) { return self->SetRate(words); }
__attribute__((naked,noipa))
int NFS_THISCALL SetStreamingRate_82b3e0(StreamingVoice*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&SetStreamingRateArgument) : "memory");
}
unsigned SetStreamingWindowArgument(StreamingVoice* self,volatile unsigned* words) { return self->SetWindow(words); }
__attribute__((naked,noipa))
unsigned NFS_THISCALL SetStreamingWindow_82b440(StreamingVoice*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
      : : [body] "i"(&SetStreamingWindowArgument) : "memory");
}
int StreamingRecordStatusArgument(StreamingVoice* self,volatile unsigned* words) { return self->RecordStatus(words); }
__attribute__((naked,noipa))
int NFS_THISCALL StreamingRecordStatus_82b460(StreamingVoice*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&StreamingRecordStatusArgument) : "memory");
}
int QueueStreamingArgument(StreamingVoice* self,volatile unsigned* words) { return self->Queue(words); }
__attribute__((naked,noipa))
int NFS_THISCALL QueueStreaming_82b4a0(StreamingVoice*, unsigned, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20"
      : : [body] "i"(&QueueStreamingArgument) : "memory");
}
int ReleaseStreamingSlotArgument(StreamingVoice* self) { return self->ReleaseSlot(); }
__attribute__((naked,noipa))
int NFS_THISCALL ReleaseStreamingSlot_82b5a0(StreamingVoice*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&ReleaseStreamingSlotArgument) : "memory");
}
void LoadStreamingBufferArgument(StreamingVoice* self,volatile unsigned* words) { self->LoadBuffer(words); }
__attribute__((naked,noipa))
void NFS_THISCALL LoadStreamingBuffer_82b5d0(StreamingVoice*, unsigned) {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tlea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tpop %%eax\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
      : : [body] "i"(&LoadStreamingBufferArgument) : "memory");
}
int CreateStreamingArgument(volatile unsigned* words) { return StreamingVoice::Create(words); }
__attribute__((naked,noipa))
int NFS_STDCALL CreateStream_82b640(void**,void*,float,int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $16"
      : : [body] "i"(&CreateStreamingArgument) : "memory");
}
}
NFS_BIND_CODE(0x0082adb0,nfs::audio::ConstructStreaming_82adb0);
NFS_DIAGNOSTIC_CODE(0x0082adb0,nfs::audio::ConstructStreaming_82adb0);
NFS_BIND_CODE(0x0082ae50,nfs::audio::DestroyStreaming_82ae50);
NFS_DIAGNOSTIC_CODE(0x0082ae50,nfs::audio::DestroyStreaming_82ae50);
NFS_BIND_CODE(0x0082b900,nfs::audio::DeleteStreaming_82b900);
NFS_DIAGNOSTIC_CODE(0x0082b900,nfs::audio::DeleteStreaming_82b900);
NFS_BIND_CODE(0x0082aeb0,nfs::audio::ClaimStreaming_82aeb0);
NFS_DIAGNOSTIC_CODE(0x0082aeb0,nfs::audio::ClaimStreaming_82aeb0);
NFS_BIND_CODE(0x0082aee0,nfs::audio::ReleaseStreamingPayload_82aee0);
NFS_DIAGNOSTIC_CODE(0x0082aee0,nfs::audio::ReleaseStreamingPayload_82aee0);
NFS_BIND_CODE(0x0082af20,nfs::audio::RescaleStreaming_82af20);
NFS_DIAGNOSTIC_CODE(0x0082af20,nfs::audio::RescaleStreaming_82af20);
NFS_BIND_CODE(0x0082b090,nfs::audio::RebuildStreamingCounters_82b090);
NFS_DIAGNOSTIC_CODE(0x0082b090,nfs::audio::RebuildStreamingCounters_82b090);
NFS_BIND_CODE(0x0082b290,nfs::audio::SetStreamingLevel_82b290);
NFS_DIAGNOSTIC_CODE(0x0082b290,nfs::audio::SetStreamingLevel_82b290);
NFS_BIND_CODE(0x0082b2f0,nfs::audio::SeekStreaming_82b2f0);
NFS_DIAGNOSTIC_CODE(0x0082b2f0,nfs::audio::SeekStreaming_82b2f0);
NFS_BIND_CODE(0x0082b320,nfs::audio::ConfigureStreaming_82b320);
NFS_DIAGNOSTIC_CODE(0x0082b320,nfs::audio::ConfigureStreaming_82b320);
NFS_BIND_CODE(0x0082b360,nfs::audio::SubmitStreaming_82b360);
NFS_DIAGNOSTIC_CODE(0x0082b360,nfs::audio::SubmitStreaming_82b360);
NFS_BIND_CODE(0x0082b380,nfs::audio::SetStreamingGroupLevel_82b380);
NFS_DIAGNOSTIC_CODE(0x0082b380,nfs::audio::SetStreamingGroupLevel_82b380);
NFS_BIND_CODE(0x0082b3e0,nfs::audio::SetStreamingRate_82b3e0);
NFS_DIAGNOSTIC_CODE(0x0082b3e0,nfs::audio::SetStreamingRate_82b3e0);
NFS_BIND_CODE(0x0082b440,nfs::audio::SetStreamingWindow_82b440);
NFS_DIAGNOSTIC_CODE(0x0082b440,nfs::audio::SetStreamingWindow_82b440);
NFS_BIND_CODE(0x0082b460,nfs::audio::StreamingRecordStatus_82b460);
NFS_DIAGNOSTIC_CODE(0x0082b460,nfs::audio::StreamingRecordStatus_82b460);
NFS_BIND_CODE(0x0082b4a0,nfs::audio::QueueStreaming_82b4a0);
NFS_DIAGNOSTIC_CODE(0x0082b4a0,nfs::audio::QueueStreaming_82b4a0);
NFS_BIND_CODE(0x0082b5a0,nfs::audio::ReleaseStreamingSlot_82b5a0);
NFS_DIAGNOSTIC_CODE(0x0082b5a0,nfs::audio::ReleaseStreamingSlot_82b5a0);
NFS_BIND_CODE(0x0082b5d0,nfs::audio::LoadStreamingBuffer_82b5d0);
NFS_DIAGNOSTIC_CODE(0x0082b5d0,nfs::audio::LoadStreamingBuffer_82b5d0);
NFS_BIND_CODE(0x0082b640,nfs::audio::CreateStream_82b640);
NFS_DIAGNOSTIC_CODE(0x0082b640,nfs::audio::CreateStream_82b640);
