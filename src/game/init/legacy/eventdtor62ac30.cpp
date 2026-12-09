#include "game/sim/interface_list_storage.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/legacy/soundai.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/legacy/class_008a6844.h"
#include "core/original_data/shared/objects.h"




// Destruct, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}


using Call62ac30Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0062AC30, 172 bytes. Destructor: the vtable 0x008A6844 goes in first.
// With +0x8 set and an object at 0x00993CC8, that object is told one
// through 0x0071F6E0. With +0xC set, every object in the pointer array at
// 0x0092FD2C (count 0x0092FD34) has slot 0x110 called; the array bounds
// are read again after each call. The base vtable 0x008A66F8 goes in last.
// Thiscall, no stack words, bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destruct_62ac30(void* self) {
    auto* const obj = static_cast<Class_008A6844*>(self);
    obj->field_0 = NFS_AT(rdata_008A6834, __builtin_offsetof(::nfs::copy::Rdata_008A6834, field_10));
    if (At<unsigned>(self, 0x8) != 0u) {
        void* const target = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
        if (target != nullptr) {
            ::nfs::audio::SoundAI::SynchronizePursuitSpeech(target, 1);
        }
    }
    if (At<unsigned>(self, 0xc) != 0u) {
        for (void** it = Global<void**>(NFS_AT(pursuitParticipantRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data)));
             it != Global<void**>(NFS_AT(pursuitParticipantRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data))) +
                       NFS_OBJ(pursuitParticipantRegistry, .count);
             ++it) {
            void* const object = *it;
            Slot<Call62ac30Fn>(object, 0x110)(object);
        }
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0062ac30, nfs::init::Destruct_62ac30);
NFS_DIAGNOSTIC_CODE(0x0062ac30, nfs::init::Destruct_62ac30);
