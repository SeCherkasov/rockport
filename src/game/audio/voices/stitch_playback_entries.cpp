#include "game/audio/voices/stitch_playback.h"

namespace nfs::audio {
void* NFS_THISCALL cSTICH_PlayBack_cSTICH_PlayBack(void* self) { return static_cast<StitchPlayback*>(self)->Construct(); }
void NFS_THISCALL DestroyPlayback_4c7900(void* self) { static_cast<StitchPlayback*>(self)->Destroy(); }
void NFS_THISCALL DestroyAllStitches_4c7980(void* self) { static_cast<StitchPlayback*>(self)->DestroyAll(); }
unsigned GetPlaybackArguments(StitchPlayback* self, const volatile unsigned* words) {
    const unsigned position = words[1];
    const unsigned bank = words[0];
    return self->Get(bank, position);
}
__attribute__((naked, noipa))
unsigned NFS_THISCALL GetStitch_4ba760(void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
      : : [body] "i"(&GetPlaybackArguments) : "memory");
}
void NFS_THISCALL Update_4cab00(void*, unsigned) { StitchPlayback::Update(); }
int PrunePlaybackArguments(const volatile unsigned* words) { return StitchPlayback::Prune(words); }
StitchPlayback* DeletePlaybackArguments(StitchPlayback* self, const volatile unsigned* words) { return self->Delete(*words); }

__attribute__((naked, noipa))
int PrunePlayBack_4ceb80(int, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&PrunePlaybackArguments) : "memory");
}
// Keep the caller's flag word accessible after Destroy().
__attribute__((naked, noipa))
StitchPlayback* NFS_THISCALL StitchPlayback::DeleteEntry(StitchPlayback*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&DeletePlaybackArguments) : "memory");
}
}
NFS_BIND_CODE(0x004caa10, nfs::audio::cSTICH_PlayBack_cSTICH_PlayBack);
NFS_DIAGNOSTIC_CODE(0x004caa10, nfs::audio::cSTICH_PlayBack_cSTICH_PlayBack);
NFS_BIND_CODE(0x004c7900, nfs::audio::DestroyPlayback_4c7900);
NFS_DIAGNOSTIC_CODE(0x004c7900, nfs::audio::DestroyPlayback_4c7900);
NFS_BIND_CODE(0x004caad0, nfs::audio::StitchPlayback::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x004caad0, nfs::audio::StitchPlayback::DeleteEntry);
NFS_BIND_CODE(0x004c7980, nfs::audio::DestroyAllStitches_4c7980);
NFS_DIAGNOSTIC_CODE(0x004c7980, nfs::audio::DestroyAllStitches_4c7980);
NFS_BIND_CODE(0x004ba760, nfs::audio::GetStitch_4ba760);
NFS_DIAGNOSTIC_CODE(0x004ba760, nfs::audio::GetStitch_4ba760);
NFS_BIND_CODE(0x004cab00, nfs::audio::Update_4cab00);
NFS_DIAGNOSTIC_CODE(0x004cab00, nfs::audio::Update_4cab00);
NFS_BIND_CODE(0x004ceb80, nfs::audio::PrunePlayBack_4ceb80);
NFS_DIAGNOSTIC_CODE(0x004ceb80, nfs::audio::PrunePlayBack_4ceb80);
