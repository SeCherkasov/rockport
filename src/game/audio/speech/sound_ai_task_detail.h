#pragma once
#include "game/sim/interface_list_storage.h"
#include "core/original.h"
#include "game/audio/legacy/soundai.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio {
bool NFS_THISCALL IsCopSpeechBusy_4bac70(void*);
void NFS_THISCALL DealWithDeadAir_71c930(void*);
void NFS_THISCALL Step_701090(void*);
}
namespace nfs::attrib { void RedistributeRequests_714410(); }
namespace nfs::audio::sound_ai_task_detail {
template<class T>T& Global(unsigned address){return *reinterpret_cast<T*>(address);}
template<class T>T& At(void* object,unsigned offset){return *reinterpret_cast<T*>(static_cast<unsigned char*>(object)+offset);}
using Query=unsigned NFS_THISCALL(void*);
using Object=void* NFS_THISCALL(void*);
using Update=void NFS_THISCALL(void*);
template<class Fn>Fn* Slot(void* object,unsigned offset){return At<Fn*>(*static_cast<void* volatile*>(object),offset);}
#define SOUND_TASK_KERNEL __attribute__((noipa,optimize("no-omit-frame-pointer")))
#define SOUND_TASK_X87 "st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)"
inline unsigned RegistryBase(){return Global<volatile unsigned>(NFS_AT(roadBlockRegistry,__builtin_offsetof(copy::InterfaceListLayout,data)));}
inline unsigned RegistryCount(){return Global<volatile unsigned>(NFS_AT(roadBlockRegistry,__builtin_offsetof(copy::InterfaceListLayout,count)));}
}
