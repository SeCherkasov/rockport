#include "game/audio/speech/sound_ai_task_detail.h"
#include "game/memory/pools/fast_memory.h"
namespace nfs::audio {
using namespace sound_ai_task_detail;
namespace {
SOUND_TASK_KERNEL void DeleteVoice(void* voice) {
    volatile unsigned anchor=0;
    register void* held asm("esi")=voice;
    asm volatile("mov (%%esi),%%eax\n\tpush $1\n\tmov %%esi,%%ecx\n\tcall *(%%eax)"
      : "+S"(held) : [anchor] "m"(anchor)
      : "eax","ecx","edx","cc","memory",SOUND_TASK_X87);
}
void ReleaseStorage(void* storage,unsigned bytes) {
    auto& pool=*reinterpret_cast<nfs::memory::FastMem*>(NFS_AT(fastMemoryPool));
    pool.Free(storage,bytes,nullptr);
}
}
unsigned SoundAI::PursuerCount() const {
    const auto& state = *static_cast<const volatile SoundAI*>(this);
    const auto first = reinterpret_cast<unsigned>(state.field_5c);
    if (first == 0) return 0;
    const auto bytes = reinterpret_cast<unsigned>(state.field_60) - first;
    return static_cast<unsigned>(__builtin_bit_cast(int, bytes) >> 3);
}

int SoundAI::VoiceWordCount() const {
    const auto& state = *static_cast<const volatile SoundAI*>(this);
    const auto first = reinterpret_cast<unsigned>(state.voiceWordsBegin);
    if (first == 0) return 0;
    const auto bytes = reinterpret_cast<unsigned>(state.voiceWordsEnd) - first;
    return __builtin_bit_cast(int, bytes) >> 2;
}

unsigned SoundAI::MusicStateReply() {
    auto& state=*static_cast<volatile SoundAI*>(this);
    if(state.field_20c==nullptr)return 0;
    void* const music=state.field_20c; // Native performs this second read.
    const unsigned reply=Slot<Query>(music,0x10)(music);
    return (reply&0xffffff00u)|static_cast<unsigned>(reply!=0xffffffffu);
}
void* SoundAI::FindRoadblockFallback() {
    unsigned base=RegistryBase();
    unsigned count=RegistryCount();
    unsigned cursor=base;
    while(cursor!=base+count*4u) {
        void* const object=*reinterpret_cast<void* volatile*>(cursor);
        if(object!=nullptr) {
            void* const inner=Slot<Object>(object,0x1c)(object);
            if(inner!=nullptr && static_cast<unsigned char>(Slot<Query>(inner,0x8c)(inner))!=0)
                return object;
            // Native skips this base refresh for a null registry entry.
            base=RegistryBase();
        }
        count=RegistryCount();
        cursor+=4u;
    }
    return nullptr;
}
void SoundAI::ReleaseGlobalVoices() {
    auto& state=*static_cast<volatile SoundAI*>(this);
    unsigned end=reinterpret_cast<unsigned>(state.field_60);
    unsigned pair=reinterpret_cast<unsigned>(state.field_5c);
    while(pair!=end) {
        void* const voice=*reinterpret_cast<void* volatile*>(pair+4u);
        if(voice!=nullptr)DeleteVoice(voice);
        end=reinterpret_cast<unsigned>(state.field_60);
        pair+=8u;
    }
    auto* const pairs=state.field_5c;
    if(pairs!=nullptr) {
        const unsigned capacity=reinterpret_cast<unsigned>(state.voicePairCapacity);
        ReleaseStorage(pairs,(capacity-reinterpret_cast<unsigned>(pairs))&~7u);
    }
    state.field_5c=nullptr;
    state.field_60=nullptr;
    state.voicePairCapacity=nullptr;
    auto* const words=state.voiceWordsBegin;
    if(words!=nullptr) {
        const unsigned capacity=reinterpret_cast<unsigned>(state.voiceWordsCapacity);
        ReleaseStorage(words,(capacity-reinterpret_cast<unsigned>(words))&~3u);
    }
    state.voiceWordsBegin=nullptr;
    state.voiceWordsEnd=nullptr;
    state.voiceWordsCapacity=nullptr;
}
}
