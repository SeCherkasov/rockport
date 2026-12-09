#include "game/audio/voices/stitch_loop_numeric.h"
#if defined(__i386__)
#include "game/audio/voices/stitch_loop.h"
#include "game/memory/pools/slotpool.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
namespace nfs::audio {
namespace {
template<class T> volatile T& Global(unsigned address){return *reinterpret_cast<volatile T*>(address);}
struct LegacyServices final:StitchLoopServices {
    StitchLoop& loop;
    explicit LegacyServices(StitchLoop& owner):loop(owner){}
    void Update(void* voice,const void* settings)override{cStichWrapper_Update(voice,settings);}
    unsigned char Pending(void* voice)override{return static_cast<StitchWrapper*>(voice)->pending;}
    void Delete(void* voice)override{
        using DeleteFn=void NFS_THISCALL(void*,int);
        (*static_cast<DeleteFn***>(voice))[0](voice,1);
    }
    void* Create()override{
        auto* voice=static_cast<StitchWrapper*>(static_cast<memory::SlotPool*>(NFS_OBJ(bss_009120C8,.field_00))->AllocateChain(1,nullptr));
        if(voice){
            StitchDescriptor* held=loop.descriptor;
            voice->vtable=NFS_AT(rdata_00896AC0,0x10);
            voice->settings.level=0x7fff;voice->settings.unk_08=0x1000;
            voice->settings.unk_00=0;voice->settings.unk_0c=0;voice->settings.unk_10=0;voice->settings.unk_14=0;
            voice->descriptor=held;
            for(auto& sample:voice->samples)sample=nullptr;
        }
        return voice;
    }
    void Play(void* raw)override{
        auto* voice=static_cast<StitchWrapper*>(raw);
        voice->settings.unk_0c=0;voice->settings.level=0;voice->settings.unk_08=0;
        cStichWrapper_Play(voice,reinterpret_cast<const unsigned*>(&voice->settings));
    }
};
}
void UpdateStitchLoopLegacy(void* raw,const void* settings,const volatile float& step){
    auto& loop=*static_cast<StitchLoop*>(raw);LegacyServices services(loop);
    StitchLoopRuntime runtime{reinterpret_cast<void* volatile*>(loop.voices),&loop.reload,&loop.remaining,&services};
    UpdateStitchLoop(runtime,settings,step);
}
}
#endif
