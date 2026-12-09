#pragma once
#include "core/original.h"
#include <cstddef>
namespace nfs::audio {
// Descriptive owner for table8C5E98: named40-byte voice entries and playback.
struct VoiceBankEntry {
    volatile unsigned unk_00, limit, unk_08, unk_0c;
    volatile int key;
    volatile unsigned active, borrowed;
    volatile int handle;
    void* volatile buffer;
    volatile unsigned stamp;
};
static_assert(sizeof(VoiceBankEntry)==0x28);
struct VoiceBank {
    volatile unsigned table;
    volatile int handle,status;
    volatile unsigned configuration,position;
    volatile int level;
    unsigned unk_18,unk_1c;
    volatile unsigned changed,unk_24;
    volatile int mark;
    unsigned unk_2c;
    volatile unsigned counters[12];
    unsigned unk_60;
    volatile int entryCount;
    VoiceBankEntry* volatile entries;
    volatile unsigned settings[4];
    unsigned buffer[32];
    void* volatile header;
    volatile unsigned groupLevel,payload;
    volatile int currentEntry;
    volatile unsigned firstChannel,rate;
    volatile int activeVoice,span,selected,remaining;
    VoiceBank* Construct(volatile unsigned*);
    void Destroy();
    VoiceBank* Delete(volatile unsigned*);
    static int Create(volatile unsigned*);
    int Queue(volatile unsigned*);
    int Take(volatile unsigned*);
    int RebuildCounters();
    int SetLevel(volatile unsigned*);
    int SetPosition(volatile unsigned*);
    int Configure(volatile unsigned*);
    int SetGroupLevel(volatile unsigned*);
    int SetRate(volatile unsigned*);
    int StreamStatus(volatile unsigned*);
    int Start(volatile unsigned*);
    int Close();
    int Apply(volatile unsigned*);
    int HasEntry(volatile unsigned*);
    VoiceBankEntry* Find(volatile unsigned*);
    VoiceBankEntry* FindFree();
    int Drop(volatile unsigned*);
    int Rebuffer(volatile unsigned*);
};
static_assert(offsetof(VoiceBank,entries)==0x68);
static_assert(offsetof(VoiceBank,header)==0xfc);
static_assert(offsetof(VoiceBank,activeVoice)==0x114);
static_assert(sizeof(VoiceBank)==0x124);
VoiceBank* NFS_THISCALL ConstructVoiceBank_82a5f0(VoiceBank*,unsigned);
void NFS_THISCALL DestroyVoiceBank_82b790(VoiceBank*);
int NFS_THISCALL DropVoiceBankEntry_82acb0(VoiceBank*,unsigned);
}
