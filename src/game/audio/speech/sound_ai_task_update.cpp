#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/sound_ai_task_detail.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/streams/sound_stream_buffer.h"
namespace nfs::audio {
using namespace sound_ai_task_detail;
namespace {
SOUND_TASK_KERNEL unsigned PublishDeadAir(SoundAI* player,volatile unsigned* incoming,bool quiet,int elapsed) {
    volatile unsigned anchor=0;
    unsigned task;
    if(quiet) {
        asm volatile("flds %[zero]\n\tmov (%%esi),%%eax\n\tfstps 0xf8(%%edi)"
          : "=a"(task) : "S"(incoming),"D"(player),[zero] "m"(NFS_OBJ(sharedFloatZero)),[anchor] "m"(anchor)
          : "cc","memory",SOUND_TASK_X87);
    } else {
        asm volatile("fildl %[elapsed]\n\tfmuls %[scale]\n\tmov (%%esi),%%eax\n\tfstps 0xf8(%%edi)"
          : "=a"(task) : "S"(incoming),"D"(player),[elapsed] "m"(elapsed),[scale] "m"(NFS_OBJ(sharedQuarterMillisecond)),[anchor] "m"(anchor)
          : "cc","memory",SOUND_TASK_X87);
    }
    return task;
}
}
bool SoundAI::SuppressesDeadAir() {
    void* const manager=Global<void* volatile>(NFS_AT(bss_00992230));
    if(manager==nullptr)return false;
    if((At<volatile unsigned>(manager,0x28)&8u)!=0)return true;
    void* const speech=reinterpret_cast<void*>(reinterpret_cast<unsigned>(At<void* volatile>(manager,0x2c))+4u);
    return !IsCopSpeechBusy_4bac70(speech);
}
int SoundAI::ElapsedDeadAirTicks() {
    void* manager=Global<void* volatile>(NFS_AT(bss_00992230));
    unsigned now=Global<volatile unsigned>(NFS_AT(publishedWorldClockTicks));
    unsigned since=now;
    if(manager!=nullptr) {
        void* const stream=At<void* volatile>(manager,0x2c);
        if(stream==nullptr)since=At<volatile unsigned>(manager,0x40);
        else {
            const bool playing=reinterpret_cast<SoundStreamBuffer*>(reinterpret_cast<unsigned>(stream)+4u)->IsPlaying();
            now=Global<volatile unsigned>(NFS_AT(publishedWorldClockTicks));
            if(!playing) {
                manager=Global<void* volatile>(NFS_AT(bss_00992230));
                since=At<volatile unsigned>(manager,0x40);
            }
        }
    }
    return __builtin_bit_cast(int,now-since);
}
void SoundAI::SynchronizeSoundActors() {
    SoundAI::SynchronizePursuit(this);
    SynchronizeActors(this);
    SynchronizePlayers(this);
    SynchronizeFormations(this);
    ShuffleActors(this);
    Step_701090(this);
    if(Global<volatile unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled))!=0 &&
       static_cast<volatile SoundAI*>(this)->field_f8>NFS_OBJ(sharedFloatZero))
        DealWithDeadAir_71c930(this);
}
void SoundAI::SynchronizeSoundRequests() {
    auto& state=*static_cast<volatile SoundAI*>(this);
    if((state.field_54&0x80u)==0) {
        void* const first=state.field_204;
        Slot<Update>(first,4)(first);
        void* const second=state.field_208;
        Slot<Update>(second,4)(second);
    }
    attrib::RedistributeRequests_714410();
}
unsigned char SoundAI::RunSoundTask(volatile unsigned* incoming) {
    const bool quiet=SuppressesDeadAir();
    const int elapsed=quiet?0:ElapsedDeadAirTicks();
    unsigned task=PublishDeadAir(this,incoming,quiet,elapsed);
    asm volatile("" : "+r"(task) : : "memory"); // One native EBP capture for both stages.
    auto& state=*static_cast<volatile SoundAI*>(this);
    if(task==static_cast<unsigned>(state.field_4c)) {
        if(Global<void* volatile>(NFS_AT(bss_009922C0))!=nullptr) {
            ReleaseGlobalVoices();
            Global<void* volatile>(NFS_AT(bss_009922C0))=nullptr;
        }
        if((state.field_54&0x80u)==0)SynchronizeSoundActors();
    }
    if(task==static_cast<unsigned>(state.field_50))SynchronizeSoundRequests();
    return 1;
}
}
