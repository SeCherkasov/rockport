#include "game/audio/vehicle/road_noise_computation.h"
#if defined(__i386__)
#include "game/audio/vehicle/road_noise_sound.h"
#include "game/audio/vehicle/wheel_sound_controller.h"
#include "game/audio/vehicle/eax_car.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "game/audio/vehicle/road_noise_construction.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/curves/sound_curves.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "game/audio/voices/stitch_loop_numeric.h"
#include "game/audio/voices/stitch_loop.h"
#include "game/memory/runtime_memory.h"
#include "game/attrib/instances/default_value.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
namespace nfs::audio {
unsigned char g_EAXIsPaused();
int NFS_THISCALL Guarded_831782(void*);
int NFS_THISCALL Guarded_83198b(void*,void*);
int RegisterUnderMutex(void*);
void NFS_THISCALL SetCsisName_4b8db0(void*,void*);
namespace {
template<class T>T& At(void* base,unsigned offset=0){return *reinterpret_cast<T*>(static_cast<unsigned char*>(base)+offset);}
template<class T>T& Global(unsigned address){return *reinterpret_cast<T*>(address);}
struct Terrain final:RoadNoiseTerrain {
    attrib::CollectionHandle storage;
    attrib::CollectionHandle* source=nullptr;
    bool occupied=false;
    unsigned Key()override{return source->Key();}
    const unsigned* Word(unsigned key)override{
        void* value=source->ValuePointer(key,0);
        if(!value)value=attrib::DefaultValuePtr(4);
        return static_cast<const unsigned*>(value);
    }
};
struct LegacyServices final:RoadNoiseServices {
    RoadNoiseSound& sound;
    Terrain surface[4],temporary[4];
    explicit LegacyServices(RoadNoiseSound& owner):sound(owner){for(unsigned i=0;i!=4;++i)surface[i].source=&sound.wheels->surfaces[i];}
    const float* Velocity()override{return &At<float>(At<void*>(sound.base.owner,0x34),0x50);}
    RoadNoiseWheelValues Wheels()override{
        auto* wheels=static_cast<volatile RoadNoiseSound&>(sound).wheels;
        return {wheels->middlePairTotals,wheels->endPairTotals,wheels->magnitudes,&wheels->endPairActive,&wheels->middlePairActive};
    }
    RoadNoiseSkids Skids()override{
        RoadNoiseSkids result{};
        void* record=static_cast<EaxCar*>(static_cast<volatile RoadNoiseSound&>(sound).base.owner)->record;
        for(unsigned i=0;i!=4;++i){result.state[i][0]=At<unsigned char>(record,0xfc+i*0x44);result.state[i][1]=At<unsigned char>(record,0xfd+i*0x44);}
        return result;
    }
    const unsigned* Parameters()override{return reinterpret_cast<const unsigned*>(static_cast<volatile RoadNoiseSound&>(sound).base.unk_10);}
    int* Output()override{return static_cast<int*>(static_cast<volatile RoadNoiseSound&>(sound).base.output);}
    bool PanEnabled()override{return At<int>(At<void*>(NFS_OBJ(bss_00911FA8,.field_00),0x24),0x24)!=0;}
    int TextureShare()override{return Global<int>(NFS_AT(data_008EE66C));}
    float LoopStep()override{return Global<float>(NFS_AT(bss_009142D8));}
    RoadNoiseTerrain& Surface(unsigned slot)override{surface[slot].source=&static_cast<volatile RoadNoiseSound&>(sound).wheels->surfaces[slot];return surface[slot];}
    RoadNoiseTerrain* BindTerrain(int wheel,bool previous)override{
        Terrain* entry=nullptr;for(auto& candidate:temporary)if(!candidate.occupied){entry=&candidate;break;}
        if(!entry)__builtin_unreachable();
        auto* record=static_cast<VehicleSoundState*>(static_cast<EaxCar*>(sound.base.owner)->record);
        entry->source=previous?record->BindPreviousWheelTerrain(&entry->storage,wheel):record->BindWheelTerrain(&entry->storage,wheel);
        entry->occupied=true;return entry;
    }
    void ReleaseTerrain(RoadNoiseTerrain* terrain)override{auto& entry=*static_cast<Terrain*>(terrain);entry.occupied=false;entry.storage.Release();}
    void Announce()override{SetCsisName_4b8db0(nullptr,&sound);}
    RoadNoiseVoice* AllocateVoice()override{return static_cast<RoadNoiseVoice*>(MessageBankRuntime::AllocateNodeLocked(sizeof(RoadNoiseVoice)));}
    void BuildVoice(RoadNoiseVoice& voice,bool transition)override{
        void* list=reinterpret_cast<void*>(transition?NFS_AT(bss_00914944):NFS_AT(bss_00914A4C));
        using Build=int(void*,void*,void*);
        if(CodeAt<Build>(0x00831a8a)(list,voice.parameters,&voice)<0){
            Guarded_83198b(list,reinterpret_cast<void*>(transition?NFS_AT(data_008F0280):NFS_AT(data_008F0278)));
            CodeAt<Build>(0x00831a8a)(list,voice.parameters,&voice);
        }
    }
    void FreeVoice(RoadNoiseVoice* voice)override{RegisterUnderMutex(voice);}
    void ReleaseVoice(RoadNoiseVoice* voice)override{if(voice->handle)Guarded_831782(voice->handle);RegisterUnderMutex(voice);}
    int Claims(RoadNoiseVoice& voice)override{int count=0;MessageBankNodeLists::ReadReferenceCount(voice.handle,&count);return count;}
    bool Paused()override{return g_EAXIsPaused()!=0;}
    void Publish(RoadNoiseVoice& voice)override{CodeAt<void NFS_THISCALL(void*,void*)>(0x0083179c)(voice.handle,voice.parameters);}
    void* CreateLoop(unsigned key)override{
        void* object=memory::runtime::Allocate(0x14);void* completed=nullptr;
        road_noise_detail::Construct(object,[&]{completed=object?ConstructStitchLoop_4cfd10(object,key):nullptr;},road_noise_detail::FreeLoopAllocation);
        return completed;
    }
    void ReleaseLoop(void* loop)override{Destroy_4b0e30(loop);memory::runtime::Release(loop);}
    void UpdateLoop(void* loop,const int (&parameters)[6],float step)override{UpdateStitchLoopLegacy(loop,parameters,step);}
    bool StitchActive(void* stitch)override{return At<unsigned char>(stitch,0x20)!=0;}
    void DeleteStitch(void* stitch)override{using Delete=void NFS_THISCALL(void*,int);(*static_cast<Delete***>(stitch))[0](stitch,1);}
    void UpdateStitch(void* stitch,const int (&parameters)[6])override{cStichWrapper_Update(stitch,parameters);}
};
static_assert(sizeof(RoadNoiseVoice)==0x30);
static_assert(sizeof(RoadNoiseLevels)==0x10);
}
void RunRoadNoiseLegacy(RoadNoiseSound& sound,unsigned operation,int mode,int side){
    LegacyServices services(sound);
    const math::KeyedFloatTableView speed{gainCurveStorage.roadNoiseSpeed.points,RoadNoiseSpeedKnots::KnotCount};
    RoadNoiseRuntime runtime{&services,&speed,&sound_curves::RoadNoiseGain(),&sound_curves::RoadNoisePitch(),
        reinterpret_cast<RoadNoiseLevels*>(&sound.middleLevel),
        reinterpret_cast<RoadNoiseVoice* volatile*>(sound.textureVoices),reinterpret_cast<RoadNoiseVoice* volatile*>(sound.surfaceVoices),
        sound.surfaceLoops,reinterpret_cast<RoadNoiseVoice* volatile*>(sound.transitionVoices),sound.transitionStitches,
        sound.transitionLevels,sound.surfaceKinds};
    switch(operation){case 0:GenerateRoadNoiseParameters(runtime);break;case 1:PlayRoadNoiseSurface(runtime,mode,side);break;case 2:PlayRoadNoiseTransition(runtime,mode,side);break;case 3:UpdateRoadNoise(runtime);break;default:GenerateRoadNoiseParameters(runtime);UpdateRoadNoise(runtime);}
}
}
#endif
