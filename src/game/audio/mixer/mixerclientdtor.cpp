#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/banks/aems_manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/message/events/hermes_handler.h"
#include "game/audio/legacy/class_00899320.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int RegisterUnderMutex(void* fn);
}  // namespace nfs::audio



// 0x004F5410, 228 bytes, thiscall, bare `ret` and no stack words -- `this` in
// ecx (`mov esi,ecx` at 0x004F5428). One caller, 0x004F79D0.
//
// A destructor, and it walks the vtable down as MSVC 7.1 wrote it: 0x00899320
// on the way in (0x004F542F), 0x008983E8 once its own members are gone
// (0x004F54C3), and 0x008967FC at the very end (0x004F54E1). All three stores
// are the original's and all three are kept -- they are what a virtual call
// landing in the middle of the teardown would see.
//
// The observer at +0x34 is unhooked first, and only when it is set.
//
// Then four owned pointers -- +0x24, +0x28, +0x2C, +0x30 -- go the way the CRT
// does it, four times over and written out four times by MSVC rather than
// looped: 0x00831782 runs the destructor of whatever the first word of the
// block points at, but only when that word is not null, and 0x00831682 then
// frees the block under the same lock. Each field is cleared afterwards, on
// the join and not inside the branch (0x004F546B, 0x004F5489, 0x004F54A7,
// 0x004F54C0), so a field that was already null is written a null again.
//
// The four blocks are written out rather than folded into a helper for the
// same reason MSVC wrote them out: a helper GCC declines to inline would put
// four calls in a body whose original makes none.
//
// The last thing is 0x004CA430 on the list at 0x00912328, which takes the
// object out of it.
//
// The MSVC exception frame -- `push -1`, the scope table at 0x0086D560, the
// fs:0 link and the trylevel writes at 0x004F543C and 0x004F54CF -- is not
// reproduced.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00831782, not ours yet: the object's own destructor under the CRT heap
// lock, thiscall with no stack words. 0x00831682 is the locked free and is
// ours since audio/registrar.cpp.
using LockedDestroyFn = void* NFS_THISCALL(void* object);
using LockedFreeFn = int(void* block);

// 0x00664CC0, ours since audio/observerunregister.cpp: cdecl, one word.

}  // namespace

void NFS_THISCALL DestructAndRetire_4f5410(void* self) {
    auto* const obj = static_cast<Class_00899320*>(self);
    obj->field_0 = ::nfs::audio::kAudioEventClientDispatch.Address();

    if (At<void*>(self, 0x34) != nullptr) {
        ::nfs::message::Unsubscribe(
            reinterpret_cast<unsigned>(At<void*>(self, 0x34)));
    }

    {
        void* const held = At<void*>(self, 0x24);
        if (held != nullptr) {
            if (At<void*>(held, 0) != nullptr) {
                ::nfs::CodeAt<LockedDestroyFn>(0x00831782u)(
                    At<void*>(held, 0));
            }
            ::nfs::Named<LockedFreeFn>(&::nfs::audio::RegisterUnderMutex)(held);
        }
        At<void*>(self, 0x24) = nullptr;
    }
    {
        void* const held = At<void*>(self, 0x28);
        if (held != nullptr) {
            if (At<void*>(held, 0) != nullptr) {
                ::nfs::CodeAt<LockedDestroyFn>(0x00831782u)(
                    At<void*>(held, 0));
            }
            ::nfs::Named<LockedFreeFn>(&::nfs::audio::RegisterUnderMutex)(held);
        }
        At<void*>(self, 0x28) = nullptr;
    }
    {
        void* const held = At<void*>(self, 0x2c);
        if (held != nullptr) {
            if (At<void*>(held, 0) != nullptr) {
                ::nfs::CodeAt<LockedDestroyFn>(0x00831782u)(
                    At<void*>(held, 0));
            }
            ::nfs::Named<LockedFreeFn>(&::nfs::audio::RegisterUnderMutex)(held);
        }
        At<void*>(self, 0x2c) = nullptr;
    }
    {
        void* const held = At<void*>(self, 0x30);
        if (held != nullptr) {
            if (At<void*>(held, 0) != nullptr) {
                ::nfs::CodeAt<LockedDestroyFn>(0x00831782u)(
                    At<void*>(held, 0));
            }
            ::nfs::Named<LockedFreeFn>(&::nfs::audio::RegisterUnderMutex)(held);
        }
        At<void*>(self, 0x30) = nullptr;
    }

    obj->field_0 = NFS_AT(rdata_008983E8);
    ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(self);
    obj->field_0 = NFS_AT(soundObjectBaseDispatch);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f5410, nfs::audio::DestructAndRetire_4f5410);
NFS_DIAGNOSTIC_CODE(0x004f5410, nfs::audio::DestructAndRetire_4f5410);
