#include "game/init/events/event_timing.h"
#if defined(__i386__)
#include "game/sim/bound_interface_registry.h"
#include "game/message/sequencer/event_client_decompression_storage.h"
#include "game/sim/interface_list_storage.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/original_data/shared/objects.h"
#include "core/opaque.h"
namespace nfs::stl {void* FindPairByKey_5d51f0(const void*,const void*,unsigned);void* NFS_THISCALL SortedFindValue8(void*,unsigned);}
namespace nfs::message {void* NFS_THISCALL FindEntry_620c60(void*,unsigned);void* NFS_THISCALL Init_6300b0(void*,void*,void*,void*,void*,void*,unsigned char,unsigned char,void*);}
namespace nfs::sweep06 {void* NFS_THISCALL UCrc32_UCrc32(void*,const char*);}
namespace nfs::init {
namespace {
template<class T>T& At(void* object,unsigned offset=0){return *reinterpret_cast<T*>(static_cast<char*>(object)+offset);}
template<class Method>Method* Slot(void* object,unsigned offset){return At<Method*>(At<void*>(object),offset);}
using Get=void* NFS_THISCALL(void*);using Word=unsigned NFS_THISCALL(void*);using Test=unsigned char NFS_THISCALL(void*);using Out=void NFS_THISCALL(void*,float*);
void* Lookup(void* data,unsigned count,unsigned key){auto* first=static_cast<char*>(data);void* pair=stl::FindPairByKey_5d51f0(first,first+count*8,key);return pair?At<void*>(pair,4):nullptr;}
void* Registry(unsigned address,unsigned key){return Lookup(At<void*>(reinterpret_cast<void*>(address),4),At<unsigned>(reinterpret_cast<void*>(address),12),key);}
struct Owners final:EventTimingOwners {
    void* BoundObject(unsigned key)override{auto& r=sim::BoundInterfaceRegistry();return Lookup(r.data,r.count,key);}
    bool SimActive(void* object)override{using Ask=int NFS_THISCALL(void*);return Slot<Ask>(object,0x20)(object)!=0;}
    void* EngineInterface(void* object)override{return stl::SortedFindValue8(At<void*>(object,4),CodeAddress(0x404020));}
    bool EngineEnabled(void* object)override{return Slot<Test>(object,0x2c)(object)!=0;}
    math::Calculation EngineValue(void* object)override{using Value=math::Calculation NFS_THISCALL(void*);return Slot<Value>(object,0x1c)(object);}
    unsigned SimId(void* object)override{return Slot<Word>(object,0x70)(object);}
    volatile unsigned char* SoundFlag(unsigned id)override{void* state=audio::VehicleSoundState::Find(reinterpret_cast<void*>(id));return state?&At<unsigned char>(state,0xb0):nullptr;}
    void* ClientObject(unsigned key)override{auto& r=message::EventClientRegistry();return Lookup(r.data,r.count,key);}
    TimedStopCall CaptureStop(void* object)override{return {object,Slot<TimedStopFunction>(object,0x58)};}
    void* CarObject(unsigned key)override{return Registry(NFS_AT(carModelIdRegistry),key);}
    unsigned ObjectKey(void* object)override{return Slot<Word>(object,0x14)(object);}
    void* CauseObject(unsigned key)override{return Registry(NFS_AT(pursuitCauseIdRegistry),key);}
    void* CauseInterface(void* object)override{return stl::SortedFindValue8(At<void*>(object,4),CodeAddress(0x402830));}
    bool CauseActive(void* object)override{return Slot<Test>(object,0x24)(object)!=0;}
    void ObjectTransform(void* object,float* matrix)override{Slot<Out>(object,0x3c)(object,matrix);}
    void* ObjectParts(void* object)override{return Slot<Get>(object,0x40)(object);}
    void* FindPart(void* object,unsigned key)override{return message::FindEntry_620c60(object,key);}
    void PartOffset(void* part,float* offset)override{CodeAt<Out>(0x620b40)(part,offset);}
    void PublishExplosion(const ExplosionEventCommand& c)override{
        unsigned params[12];message::Init_6300b0(params,reinterpret_cast<void*>(c.interval),reinterpret_cast<void*>(c.elapsed),
            reinterpret_cast<void*>(c.lifetime),const_cast<float*>(c.position),reinterpret_cast<void*>(c.handle),c.first,c.second,reinterpret_cast<void*>(c.flags));
        struct Header{unsigned words[4];};const Header header{{params[0],params[1],params[2],Opaque(0u)}};
        unsigned crc;sweep06::UCrc32_UCrc32(&crc,reinterpret_cast<const char*>(NFS_AT(rdata_008A7C90)));
        using Send=void(unsigned,Header);CodeAt<Send>(0x41cb10)(crc,header);
    }
};
}
void RunTimingEventLegacy(void* event,TimingEventKind kind){
    Owners owners;EventTimingRuntime runtime{owners,reinterpret_cast<void*>(NFS_AT(rdata_008A66F8)),
        reinterpret_cast<void*>(NFS_AT(rdata_008A717C,0x10)),reinterpret_cast<void*>(NFS_AT(rdata_008A736C,0xc)),
        reinterpret_cast<void*>(NFS_AT(rdata_008A7598,0x10)),reinterpret_cast<void*>(NFS_AT(rdata_008A7678,0x10)),
        *reinterpret_cast<volatile float*>(NFS_AT(data_0090D9D4)),*reinterpret_cast<const volatile unsigned*>(NFS_AT(sharedNullGameKey))};
    auto& table=At<TimingEventVtable volatile>(event);
    if(kind==TimingEventKind::Explosion){
        CompleteExplosionEvent({{table,At<volatile unsigned>(event,0x2c)},At<volatile unsigned>(event,8),At<volatile float>(event,0xc),
            At<volatile float>(event,0x10),At<volatile float>(event,0x14),At<volatile unsigned>(event,0x18),At<volatile unsigned>(event,0x1c),
            At<volatile unsigned>(event,0x20),At<volatile unsigned>(event,0x24),At<volatile unsigned>(event,0x28)},runtime);
    }else{
        TimingEventView view{table,At<volatile unsigned>(event,kind==TimingEventKind::Moment?0xc:8)};
        if(kind==TimingEventKind::EngineSound)CompleteEngineSoundEvent(view,runtime);
        else if(kind==TimingEventKind::TimedStop)CompleteTimedStopEvent(view,runtime);
        else CompleteMomentEvent(view,runtime);
    }
}
}
#endif
