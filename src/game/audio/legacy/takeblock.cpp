#include "game/audio/speech/current_sound_ai.h"
#include "core/field.h"
#include "game/memory/pools/slotpool.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// TakeBlock, zSpeech.obj.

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

}  // namespace

// 0x00704630, 39 bytes. A speech block: from the pool at +0x238 of
// [0x00993CC8] (SlotPool::Malloc, 0x00465FD0, thiscall: 1, 0; `ret 0x8`)
// when the object is there and the pool is not exhausted (+0x18 against
// +0x2C), otherwise the word at 0x00911FBC. cdecl, bare `ret`.
void* TakeBlock_704630() {
    void* const owner = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (owner != nullptr) {
        void* const pool = At<void*>(owner, 0x238);
        if (At<unsigned>(pool, 0x18) != At<unsigned>(pool, 0x2c)) {
            return static_cast<memory::SlotPool*>(pool)->AllocateChain(1, nullptr);
        }
    }
    return NFS_OBJ(bss_00911FBC, .field_00);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00704630, nfs::audio::TakeBlock_704630);
NFS_DIAGNOSTIC_CODE(0x00704630, nfs::audio::TakeBlock_704630);
