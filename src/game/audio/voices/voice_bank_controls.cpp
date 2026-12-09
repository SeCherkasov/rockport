#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/voices/voice_bank_detail.h"
namespace nfs::audio {
using namespace bank_detail;
int VoiceBank::SetLevel(volatile unsigned* words) {
    const int held=static_cast<int>(words[0]);
    if(held<0 || held>127) return 0;
    const int current=ReadVirtual(this,0x2c);
    if(current==held || current<0) return 0;
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int answer=VoiceDescriptionTable::SetGroupLevel(activeVoice,held);
    ::nfs::audio::AudioLibraryMutex::Leave();
    void* destination=header;
    level=held; Field<unsigned char>(destination,0)=static_cast<unsigned char>(held);
    return answer;
}
int VoiceBank::SetPosition(volatile unsigned* words) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    const unsigned held=words[0];
    const int answer=VoiceDescriptionTable::SetGroupMemberByte(activeVoice,static_cast<int>(held));
    ::nfs::audio::AudioLibraryMutex::Leave();
    void* destination=header;
    position=held; Field<unsigned char>(destination,4)=static_cast<unsigned char>(held);
    return answer;
}
int VoiceBank::Configure(volatile unsigned* words) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    const unsigned second=words[1],first=words[0];
    const int answer=VoiceDescriptionTable::SetGroupSlotLevel(activeVoice,static_cast<int>(first),static_cast<int>(second));
    words[1]=static_cast<unsigned>(answer);
    ::nfs::audio::AudioLibraryMutex::Leave();
    const int heldAnswer=static_cast<int>(words[1]);
    configuration=second; firstChannel=first; return heldAnswer;
}
int VoiceBank::SetGroupLevel(volatile unsigned* words) {
    const int held=static_cast<int>(words[0]);
    if(held<0 || held>0x4000) return 0;
    const int current=ReadVirtual(this,0x44);
    if(current==held || current<0) return 0;
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int answer=VoiceDescriptionTable::SetGroupBalance(activeVoice,held);
    ::nfs::audio::AudioLibraryMutex::Leave();
    void* destination=header;
    groupLevel=static_cast<unsigned>(held);
    Field<unsigned short>(destination,0xc)=static_cast<unsigned short>(held);
    return answer;
}
int VoiceBank::SetRate(volatile unsigned* words) {
    const int held=static_cast<int>(words[0]);
    if(held<0x800 || held>0x2000) return 0;
    const int current=ReadVirtual(this,0x4c);
    if(current==held || current<0) return 0;
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int answer=VoiceDescriptionTable::SetGroupRate(activeVoice,held);
    ::nfs::audio::AudioLibraryMutex::Leave();
    Field<unsigned short>(header,0xe)=static_cast<unsigned short>(held);
    return answer;
}
int VoiceBank::Close() {
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int answer=VoiceDescriptionTable::StopGroup(activeVoice);
    ::nfs::audio::AudioLibraryMutex::Leave();
    const unsigned heldTable=table;
    counters[3]=1; activeVoice=-1; handle=-1;
    using Notify=void NFS_THISCALL(void*);
    reinterpret_cast<Notify*>(Load(*reinterpret_cast<volatile unsigned*>(heldTable+8)))(this);
    return answer;
}
}
