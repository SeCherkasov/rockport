#include "game/audio/speech/current_sound_ai.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/pools/slotpool.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// AttachVoice, zSpeech.obj.

// zSpeech.obj: attach a speech voice object for an actor.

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

using Object70da60Fn = void* NFS_THISCALL(void* self);
using Handle70da60Fn = unsigned NFS_THISCALL(void* self);
using Plain70da60Fn = void NFS_THISCALL(void* self);
// 0x00707900 -- the voice's base constructor: thiscall, `ret 0x10`.
using Construct70da60Fn = void* NFS_THISCALL(void* self, int kind,
                                             unsigned handle, int size,
                                             int flag);
// 0x004CF6B0 -- sorted insert of (key, value): thiscall, `ret 0x8`.
using Insert70da60Fn = void NFS_THISCALL(void* map, unsigned key,
                                         void* value);

// Slot `offset` of the table in the object's first word.
template <class Fn>
Fn* Slot70da60(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(At<unsigned char*>(object, 0x0) + offset);
}

}  // namespace

// 0x0070DA60, 233 bytes. The actor's slot 0x04 answer gives through its slot
// 0x34 a handle. The voice's memory comes from the pool at +0x238 of the
// speech manager at 0x00993CC8 (SlotPool::Malloc 0x00465FD0 with 1 and 0)
// when the manager exists and the pool's +0x18 differs from its +0x2C;
// otherwise it is the word at 0x00911FBC. Non-null memory is built as kind 2
// with the handle, 0x40 and 1 (0x00707900) and gets the vtable 0x008B2278.
// The handle and the voice (possibly null) go into the map at +0x58
// (0x004CF6B0) and the voice to +0xE0. Mode +0x138 of 1 sets bit 6 of
// +0x54; modes 0 and 0x3E7 do nothing more; any other calls the voice's
// slot 0xF4 -- through a null voice too, as the original does. The EH frame
// only unwinds the allocation. thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL AttachVoice_70da60(void* self, void* actor) {
    void* const owner = Slot70da60<Object70da60Fn>(actor, 0x4)(actor);
    const unsigned handle = Slot70da60<Handle70da60Fn>(owner, 0x34)(owner);
    void* memory = nullptr;
    bool taken = false;
    void* const manager = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (manager != nullptr) {
        void* const pool = At<void*>(manager, 0x238);
        if (At<unsigned>(pool, 0x18) != At<unsigned>(pool, 0x2c)) {
            memory =
                static_cast<::nfs::memory::SlotPool*>(pool)->AllocateChain(1, nullptr);
            taken = true;
        }
    }
    if (!taken) {
        memory = NFS_OBJ(bss_00911FBC, .field_00);
    }
    void* voice;
    if (memory != nullptr) {
        ::nfs::CodeAt<Construct70da60Fn>(0x00707900u)(memory, 2, handle, 0x40,
                                                      1);
        At<unsigned>(memory, 0x0) = NFS_AT(rdata_008B21EC, 0x8c);
        voice = memory;
    } else {
        voice = ::nfs::Opaque<void*>(nullptr);
    }
    ::nfs::CodeAt<Insert70da60Fn>(0x004cf6b0u)(
        static_cast<unsigned char*>(self) + 0x58, handle, voice);
    const int mode = At<int>(self, 0x138);
    At<void*>(self, 0xe0) = voice;
    if (mode == 1) {
        At<unsigned>(self, 0x54) |= 0x40u;
        return;
    }
    if (mode == 0x3e7 || mode == 0) {
        return;
    }
    Slot70da60<Plain70da60Fn>(voice, 0xf4)(voice);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070da60, nfs::audio::AttachVoice_70da60);
NFS_DIAGNOSTIC_CODE(0x0070da60, nfs::audio::AttachVoice_70da60);
