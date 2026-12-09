#pragma once
#include "game/audio/streams/stream_voice_status.h"
#include "game/audio/voices/sound_voice_slot.h"
#include "game/audio/streams/streaming_voice.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio {
void* NFS_THISCALL Construct_82a280(void*);
int SetByte_f0_81d06c(int,int);
int SetChannelValue_81cfcc(int,int,int);
int SetChannelFigure_81d5f2(int,int,float);
int SetGroupLevel_81d0a3(int,int);
int SetWord_fa_81d0e6(int,int);
int LevelOrStored_863077(int);
unsigned VoicePair_81d55b(int,int);
int Play_81cb57(int,int,int,int,int);
int VoiceState_81cb91(int,int*);
int Start_81c4b0(int,int,int,int);
int StartAt_81cd54(int,int,int,int);
int SetSigned20_81cd74(int,int);
int NFS_THISCALL Describe_82a310(void*,void*);
}
namespace nfs::audio::stream_detail {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> volatile T& Field(void* p,unsigned offset) { return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p)+offset); }
inline unsigned Load(const volatile unsigned& word) { unsigned value; asm volatile("mov %1,%0" : "=r"(value) : "m"(word) : "memory"); return value; }
inline void CopyWords(volatile unsigned* destination,const volatile unsigned* source,unsigned count) {
    while(count--) { const unsigned value=*source++; *destination++=value; }
}
using ReadInt = int NFS_THISCALL(void*);
inline int ReadVirtual(StreamingVoice* self,unsigned offset) {
    const unsigned table=self->table;
    return reinterpret_cast<ReadInt*>(Load(*reinterpret_cast<volatile unsigned*>(table+offset)))(self);
}
inline unsigned OwnTable() { return reinterpret_cast<unsigned>(&::nfs::copy::raw::rdata_008C5F30); }
inline unsigned BaseTable() { return NFS_AT(rdata_008C5DE8,0x20); }
}
