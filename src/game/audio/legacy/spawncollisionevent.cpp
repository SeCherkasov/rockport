#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/attrib/legacy/sound_collisionevent.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/memory/runtime_memory.h"

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double NearestLeadingEntryDistance(const void* point);;
using NearestLeadingEntryDistanceFn = long double(const void* point);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// SpawnCollisionEvent, zEAXSound.obj.

namespace nfs::audio {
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

}  // namespace

// 0x004CA830, 227 bytes. Spawns a collision sound event for `source` when
// it is not farther than 0x00890FC8 from the view (0x004BA050, cdecl, wide
// answer; `test ah,0x41; je` at 0x004CA85C leaves only "greater" out, so
// an unordered distance goes on), the word 0x008F86F8 is set and the
// source's +0x38 is set. The event is 0x110 bytes (0x00652AD0, cdecl) built
// by 0x004C7650 (thiscall, `ret 0x8`: source, 0); a failed allocation
// leaves a null event that is read as it is in the original. With +0xF8
// set, 0x00911FA8 set and the manager at 0x00911F7C present, the manager's
// slot +0xC (thiscall, event) gives a list whose slot +0xC takes the
// event, +0xF4 is counted up and the event is the answer. Otherwise it is
// destroyed through its slot +0x0 (thiscall, 1) and the answer is null.
// The EH frame only unwinds. Cdecl, bare `ret`.
using Spawn4ca830DistanceFn = long double(void* source);
using Spawn4ca830FindFn = void* NFS_THISCALL(void* manager, void* event);
using Spawn4ca830AddFn = void NFS_THISCALL(void* list, void* event);
using Spawn4ca830DestroyFn = void NFS_THISCALL(void* event, int free);

void* SpawnCollisionEvent_4ca830(void* source) {
    const long double distance =
        ::nfs::Named<::nfs::math::NearestLeadingEntryDistanceFn>(&::nfs::math::NearestLeadingEntryDistance)(source);
    if (distance > NFS_OBJ(earlySharedFloatHundred, .value)) {
        return nullptr;
    }
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return nullptr;
    }
    if (At<void*>(source, 0x38) == nullptr) {
        return nullptr;
    }
    void* const block =
        ::nfs::memory::runtime::Allocate(0x110u);
    void* const event =
        block != nullptr
            ? ::nfs::attrib::Sound_CollisionEvent::Initialize(
                  static_cast<::nfs::attrib::Sound_CollisionEvent*>(block),
                  source, 0)
            : ::nfs::Opaque<void*>(nullptr);
    if (At<int>(event, 0xf8) != 0 && NFS_OBJ(bss_00911FA8, .field_00) != nullptr) {
        void* const manager = NFS_OBJ(bss_00911F7C);
        if (manager != nullptr) {
            void* const list = Slot<Spawn4ca830FindFn>(manager, 0xc)(manager,
                                                                     event);
            if (list != nullptr) {
                Slot<Spawn4ca830AddFn>(list, 0xc)(list, event);
                ++At<int>(event, 0xf4);
                return event;
            }
        }
    }
    Slot<Spawn4ca830DestroyFn>(event, 0x0)(event, 1);
    return nullptr;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004CA920, 234 bytes. The one-shot sibling of 0x004CA830: with the word
// 0x008F86F8 set, the source not farther than 0x00890FC8 from the view
// (0x004BA050, cdecl, wide; `test ah,0x41; je` at 0x004CA959 so unordered
// goes on) and its +0x38 set, a 0x110-byte event (0x00652AD0, cdecl) is
// built by 0x004C7650 (thiscall, `ret 0x8`: source, 1); a failed
// allocation leaves a null event that is read as in the original. With
// +0xD8 set, 0x00911FA8 set and the manager at 0x00911F7C present, the
// manager's slot +0xC (thiscall, event) gives a list whose slot +0xC takes
// the event. Otherwise the event is destroyed through its slot +0x0
// (thiscall, 1). The answer is null on every path (`xor eax,eax` at
// 0x004CA9CD). The EH frame only unwinds. Cdecl, bare `ret`.
using Spawn4ca920DistanceFn = long double(void* source);
using Spawn4ca920FindFn = void* NFS_THISCALL(void* manager, void* event);
using Spawn4ca920AddFn = void NFS_THISCALL(void* list, void* event);
using Spawn4ca920DestroyFn = void NFS_THISCALL(void* event, int free);

void* SpawnCollisionEvent_4ca920(void* source) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        return nullptr;
    }
    const long double distance =
        ::nfs::Named<::nfs::math::NearestLeadingEntryDistanceFn>(&::nfs::math::NearestLeadingEntryDistance)(source);
    if (distance > NFS_OBJ(earlySharedFloatHundred, .value)) {
        return nullptr;
    }
    if (At<void*>(source, 0x38) == nullptr) {
        return nullptr;
    }
    void* const block =
        ::nfs::memory::runtime::Allocate(0x110u);
    void* const event =
        block != nullptr
            ? ::nfs::attrib::Sound_CollisionEvent::Initialize(
                  static_cast<::nfs::attrib::Sound_CollisionEvent*>(block),
                  source, 1)
            : ::nfs::Opaque<void*>(nullptr);
    if (At<int>(event, 0xd8) != 0 && NFS_OBJ(bss_00911FA8, .field_00) != nullptr) {
        void* const manager = NFS_OBJ(bss_00911F7C);
        if (manager != nullptr) {
            void* const list = Slot<Spawn4ca920FindFn>(manager, 0xc)(manager,
                                                                     event);
            if (list != nullptr) {
                Slot<Spawn4ca920AddFn>(list, 0xc)(list, event);
                return nullptr;
            }
        }
    }
    Slot<Spawn4ca920DestroyFn>(event, 0x0)(event, 1);
    return nullptr;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ca830, nfs::audio::SpawnCollisionEvent_4ca830);
NFS_DIAGNOSTIC_CODE(0x004ca830, nfs::audio::SpawnCollisionEvent_4ca830);
NFS_BIND_CODE(0x004ca920, nfs::audio::SpawnCollisionEvent_4ca920);
NFS_DIAGNOSTIC_CODE(0x004ca920, nfs::audio::SpawnCollisionEvent_4ca920);
