#pragma once
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/voices/voice_bank.h"
#include "game/audio/voices/voice_group_playback.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio {
void* NFS_THISCALL Construct_82a280(void*);
int UnloadSlot_81f86b(int);
int ReadHeader_862fbb(int,int,unsigned char*,unsigned char*,void*);
int Remaining_862f00(int);
int Level_862eb8(int);

}
namespace nfs::sweep16 {
int SwapVoiceBuffer_8221d3(void*,int);
}
namespace nfs::audio::bank_detail {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> volatile T& Field(void* p,unsigned offset) { return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p)+offset); }
inline unsigned Load(const volatile unsigned& word) { unsigned value; asm volatile("mov %1,%0" : "=r"(value) : "m"(word) : "memory"); return value; }
inline int ReadVirtual(VoiceBank* self,unsigned offset) {
    using Read = int NFS_THISCALL(void*);
    const unsigned table=self->table;
    return reinterpret_cast<Read*>(Load(*reinterpret_cast<volatile unsigned*>(table+offset)))(self);
}
using Count = int NFS_THISCALL(void*);
inline int ReadCount(VoiceBank* self) { const unsigned table=self->table; return reinterpret_cast<Count*>(Load(*reinterpret_cast<volatile unsigned*>(table+0x70)))(self); }
VoiceBankEntry* FindDispatched(VoiceBank*,unsigned);
inline unsigned OwnTable() { return reinterpret_cast<unsigned>(&::nfs::copy::raw::rdata_008C5E98); }
inline unsigned BaseTable() { return NFS_AT(rdata_008C5DE8,0x20); }
}
