#include "game/audio/state/audio_clock_state.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/voices/voice_bank_detail.h"
namespace nfs::audio {
using namespace bank_detail;
namespace {
struct SelectedEntry { VoiceBankEntry* entry; unsigned where; };
__attribute__((noipa,optimize("no-omit-frame-pointer")))
SelectedEntry SelectStartEntry(VoiceBank* self,volatile unsigned* words) {
    register VoiceBank* held asm("esi")=self; unsigned where; VoiceBankEntry* entry;
    asm volatile("mov (%%esi),%%eax\n\tmov %[words],%%edx\n\tmov 4(%%edx),%%edi\n\tmov %%edi,%%ecx\n\tshr $16,%%ecx\n\tpush %%ecx\n\tmov %%esi,%%ecx\n\tcall *0x74(%%eax)"
      : "=a"(entry),"=D"(where),"+S"(held) : [words] "m"(words)
      : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return {entry,where};
}
}
int VoiceBank::Start(volatile unsigned* words) {
    const SelectedEntry held=SelectStartEntry(this,words);
    VoiceBankEntry* entry=held.entry;
    if(entry==nullptr || entry->handle<0) return -1;
    const unsigned count=words[2];
    currentEntry=static_cast<int>((held.where&0xffffu)+count-1u);
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int previous=activeVoice;
    const int name=entry->handle;
    words[1]=static_cast<unsigned>(name);
    if(previous>=0) VoiceDescriptionTable::StopGroup(previous);
    void* format=header;
    const int position=currentEntry;
    const int bank=entry->handle;
    const int voice=VoiceGroupPlayback::PostBankEvent(bank,position,reinterpret_cast<int>(format));
    if(voice>=0) {
        const unsigned second=configuration,first=firstChannel;
        VoiceDescriptionTable::SetGroupSlotLevel(voice,static_cast<int>(first),static_cast<int>(second));
    }
    handle=static_cast<int>(words[1]);
    ::nfs::audio::AudioLibraryMutex::Leave();
    if(voice<0) { activeVoice=-1; return voice; }
    const unsigned heldCount=words[2],first=words[0],last=words[4];
    remaining=static_cast<int>(heldCount-1u); activeVoice=voice;
    selected=static_cast<int>(first); rate=last;
    entry->stamp=Field<unsigned>(reinterpret_cast<void*>(NFS_ADDR(::nfs::audio::AudioGroupTimestamp())),0);
    changed=1; return voice;
}
}
