#include "game/audio/legacy/soundai.h"
#include "core/original.h"
#include "core/hook.h"
namespace nfs::audio {
__attribute__((noipa)) unsigned NFS_THISCALL MusicStateReplyArguments(void* self){return static_cast<SoundAI*>(self)->MusicStateReply();}
__attribute__((naked,noipa)) bool NFS_THISCALL IsMusicActive_701070(void*) {
    asm volatile("jmp %P0" : : "i"(&MusicStateReplyArguments));
}
__attribute__((noipa)) void* NFS_THISCALL RoadblockFallbackArguments(void* self){return static_cast<SoundAI*>(self)->FindRoadblockFallback();}
__attribute__((naked,noipa)) void* NFS_THISCALL GetRoadblock_704e00(void*) {
    asm volatile("mov 0x130(%%ecx),%%eax\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
      "mov %%eax,%%ecx\n\tmov (%%ecx),%%eax\n\tjmp *0x3c(%%eax)\n1:\n\tjmp %P[body]"
      : : [body] "i"(&RoadblockFallbackArguments) : "memory");
}
void NFS_THISCALL ForceGlobalVoiceChange_70ef40(void* self){static_cast<SoundAI*>(self)->ReleaseGlobalVoices();}
__attribute__((noipa)) unsigned char SoundTaskArguments(SoundAI* self,volatile unsigned* words){return self->RunSoundTask(words);}
__attribute__((naked,noipa)) unsigned char NFS_THISCALL OnTask_721560(void*,int,int) {
    asm volatile("lea 4(%%esp),%%eax\n\tsub $8,%%ecx\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
      "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
      : : [body] "i"(&SoundTaskArguments) : "memory");
}
}
NFS_BIND_CODE(0x00701070,nfs::audio::IsMusicActive_701070);
NFS_DIAGNOSTIC_CODE(0x00701070,nfs::audio::IsMusicActive_701070);
NFS_BIND_CODE(0x00704e00,nfs::audio::GetRoadblock_704e00);
NFS_DIAGNOSTIC_CODE(0x00704e00,nfs::audio::GetRoadblock_704e00);
NFS_BIND_CODE(0x0070ef40,nfs::audio::ForceGlobalVoiceChange_70ef40);
NFS_DIAGNOSTIC_CODE(0x0070ef40,nfs::audio::ForceGlobalVoiceChange_70ef40);
NFS_BIND_CODE(0x00721560,nfs::audio::OnTask_721560);
NFS_DIAGNOSTIC_CODE(0x00721560,nfs::audio::OnTask_721560);
