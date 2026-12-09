#include "game/init/events/race_nis_numeric.h"
#if defined(__i386__)
#include "game/init/events/race_nis_event.h"
#include "game/init/original_data/owned_record_names.h"
#include "game/init/original_data/objects.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/camera/controllers/ice_manager_storage.h"
#include "game/message/events/arena.h"
#include "game/sim/creation_registry.h"
#include "game/sim/registered_interface.h"
#include "game/sim/object_index_storage.h"
#include "game/sim/object_index_lifetime.h"
#include "game/sim/interface_index_storage.h"
#include "game/sim/cinematic_storage.h"
#include "game/race/status/race_publication.h"
#include "game/race/parameters/race_parameters.h"
#include "game/nis/sequence_names.h"
#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"
#include <bit>
namespace nfs::frontend { int NFS_THISCALL Check_469120(const void*); }
namespace nfs::str { int Format(char*,const char*,...); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*,unsigned); }
namespace nfs::init {
namespace {
template<class T>T Read(const void* object,unsigned offset=0){return *reinterpret_cast<const volatile T*>(static_cast<const char*>(object)+offset);}
template<class T>T Global(unsigned address){return Read<T>(reinterpret_cast<void*>(address));}
template<class Method>Method* Slot(void* object,unsigned offset){return Read<Method*>(Read<void*>(object),offset);}
using Get=void* NFS_THISCALL(void*);
using Test=unsigned char NFS_THISCALL(void*);
using Out=void NFS_THISCALL(void*,float*);
__attribute__((naked)) void* CreateWithContext(unsigned,const void*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "push 12(%%ebp)\n\tpush $0\n\tpush $0\n\tpush $0\n\tpush 8(%%ebp)\n\tcall %P[create]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [create]"i"(&sim::CreationRegistry::CreateActivity));
}
struct Owners final:RaceNISOwners {
    char* CopyText(void* event,const char* text)override{return message::EventArena::CopyText(event,text);}
    void UnwindEvent(void* event)override{message::QueuedEvent::ResetBaseStorage(event);}
    bool DirectorActive()override{return Global<void*>(sim::CinematicDirectorAddress())!=nullptr;}
    bool MomentForced()override{return Global<unsigned char>(NFS_AT(data_0090D9D8))!=0;}
    bool GameReady()override{
        void* game=Global<void*>(NFS_AT(bss_0091CF90));return Read<unsigned char>(Read<void*>(game,0x10),0x47)!=0;
    }
    bool FrontendBlocked()override{return static_cast<unsigned char>(frontend::Check_469120(Global<void*>(NFS_AT(bss_0091CF90))))!=0;}
    bool CameraBlending()override{return camera::CurrentDriveCameraState().secondaryBlendActive!=0;}
    bool RacePermitsMoment()override{
        void* race=Read<void*>(Global<void*>(race::PublishedRaceStatus::Address()),0x1968);
        return !race||static_cast<unsigned char>(static_cast<race::RaceParameters*>(race)->ReadFlag(0x2b1f54f6u,7))!=0;
    }
    void* PlayerRecord()override{return sim::SimulationObjectIndexSlots::FirstObject(1);}
    void* RecordAuxiliary(void* record)override{return Slot<Get>(record,0xac)(record);}
    void* AuxiliaryPlayer(void* first)override{return Slot<Get>(first,0xa0)(first);}
    bool AuxiliaryBlocked(void* second)override{return Slot<Test>(second,0x74)(second)!=0;}
    void* PlayerCar(void* record)override{return Slot<Get>(record,4)(record);}
    void* const* Entries()override{return Global<void* const*>(sim::ObjectIndexStorage::Address(sim::ObjectIndexStorage::WordsOffset(4)));}
    unsigned Count()override{return Global<unsigned>(sim::ObjectIndexStorage::Address(sim::ObjectIndexStorage::CountOffset(4)));}
    bool EntryEnabled(void* entry)override{return Slot<Test>(entry,0x88)(entry)!=0;}
    bool EntryTypeMatches(void* entry)override{return Read<unsigned>(Slot<Get>(entry,0x44)(entry))==Global<unsigned>(NFS_AT(bss_0092C52C));}
    void* EntryAI(void* entry)override{void* result=nullptr;return sim::RegisteredInterface::FindNative<sim::RegisteredInterface::Kind::VehicleAI>(entry,&result)?result:nullptr;}
    void* AIHolder(void* ai)override{return Slot<Get>(ai,0x64)(ai);}
    bool HolderActive(void* holder)override{return Read<unsigned char>(holder,0x2c)!=0;}
    void* HolderCar(void* holder)override{return Read<void*>(holder,0x1c);}
    int CarId(void* car)override{using Id=int NFS_THISCALL(void*);return Slot<Id>(car,0x70)(car);}
    const float* CarPosition(void* car)override{return static_cast<const float*>(Slot<Get>(car,0x60)(car));}
    const float* EntryPosition(void* entry)override{return static_cast<const float*>(Slot<Get>(entry,0xc)(entry));}
    void* CarBody(void* car)override{return Slot<Get>(car,0x54)(car);}
    void BodyDirection(void* body,float* result)override{Slot<Out>(body,0x34)(body,result);}
    void ClearPlaybackNames()override{
        camera::ICEManager::SetPlaybackNamesEntry(reinterpret_cast<camera::ICEManager*>(NFS_AT(iceManagerStorage)),
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
    }
    void* CreateActivity(unsigned key,const void* context)override{return CreateWithContext(key,context);}
    void* SceneInterface(void* handler)override{return stl::SortedFindValue8(Read<void*>(handler,4),CodeAddress(0x445660));}
    int PlayerCarCount()override{return Global<int>(sim::ObjectIndexStorage::Address(sim::ObjectIndexStorage::CountOffset(6)));}
    void* FirstPlayerCar()override{return sim::SimulationObjectIndexSlots::FirstObject(6);}
    void* NextPlayerCar(void* car)override{using Next=void* NFS_THISCALL(void*,unsigned);return CodeAt<Next>(0x4790e0)(static_cast<char*>(car)+8,6);}
    void FormatCarName(char* destination,const char* format,unsigned number)override{str::Format(destination,format,number);}
    void AddCar(void* scene,unsigned key,void* car)override{using Add=void NFS_THISCALL(void*,unsigned,void*);Slot<Add>(scene,4)(scene,key,car);}
    void CarTransform(void* car,float* matrix)override{Slot<Out>(car,0x64)(car,matrix);}
    void PreMovie(void* scene,const char* name)override{using Movie=void NFS_THISCALL(void*,const char*);Slot<Movie>(scene,0x1c)(scene,name);}
    void PostMovie(void* scene,const char* name)override{using Movie=void NFS_THISCALL(void*,const char*);Slot<Movie>(scene,0x20)(scene,name);}
    void Start(void* scene,const float* position,float heading)override{using Start=void NFS_THISCALL(void*,const float*,unsigned);Slot<Start>(scene,0xc)(scene,position,std::bit_cast<unsigned>(heading));}
    void Load(void* scene,unsigned kind,const char* name,unsigned track)override{using Load=void NFS_THISCALL(void*,unsigned,const char*,unsigned,unsigned);Slot<Load>(scene,0x28)(scene,kind,name,track,1);}
    void* Listener()override{
        if(Global<unsigned>(sim::RegisteredInterfaceIndices::Address(sim::kWorldPlayerCountOffset))==0)return nullptr;
        return Read<void*>(Global<void*>(sim::RegisteredInterfaceIndices::Address(sim::kWorldPlayerWordsOffset)));
    }
    bool ListenerActive(void* listener)override{return Slot<Test>(listener,0x40)(listener)!=0;}
    void NotifyListener(void* listener)override{using Notify=void NFS_THISCALL(void*);Slot<Notify>(listener,0x50)(listener);}
};
}
void RunRaceNISEventLegacy(RaceNISEvent& event,RaceNISArguments& args){
    Owners owners;RaceNISWork work;
    const char* names[]{reinterpret_cast<const char*>(NFS_AT(rdata_008A7D90)),reinterpret_cast<const char*>(NFS_AT(rdata_008A7D88)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A7D80)),reinterpret_cast<const char*>(NFS_AT(introEventToken))};
    RaceNISRuntime runtime{owners,*reinterpret_cast<const volatile float*>(NFS_AT(data_0090D9D4)),names,
        reinterpret_cast<const char*>(NFS_AT(rdata_00893AD0)),nis::kNumberedActorNames->carFormat,
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
        reinterpret_cast<void*>(NFS_AT(playRaceNisEventBaseTable)),work};
    RaceNISEventView view{&event,*reinterpret_cast<RaceNISVtable volatile*>(&event.vtable),event.charge,event.marker,event.scene,event.sceneType,
        event.player,event.track,event.preMovie,event.postMovie};
    ConstructRaceNISEvent(view,runtime,args);
}
}
#endif
