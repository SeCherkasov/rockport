#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/banks/aems_manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int RegisterUnderMutex(void* fn);;
using RegisterUnderMutexFn = int(void* fn);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Five destructors of EAXSound device objects, 0x004E8C50 through 0x004F8AC0.
//
// Four of them end the same way, and the ending is the shape MSVC gives to a
// destructor that has a base class: the derived vtable is written first, the
// object's own members are given up, the base vtable is written, the registry
// at 0x00912328 is told to take the object off itself, and the last vtable of
// all goes in after that call rather than before it.
//
// The SEH frames the originals open are not reproduced. The module is built
// without exceptions and the frames exist only to run the same tail again on
// an unwind that cannot happen here; the ordinary path is the only one the
// retail build has. audio/factories.cpp records the same decision.
//
// Two of the four release a member block at +0x28 first, and that release has
// its own shape: the block's first word, if there is one, is destroyed under
// the CRT heap lock, and the block itself goes back to the CRT allocator.
// audio/carsfxleaves.cpp describes the same pair of calls.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00831782 -- the object's own destructor run under the CRT heap lock. It is
// handed the member's first word, not the member.
using LockedFn = void* NFS_THISCALL(void*);

// 0x00831682 -- free() with the heap lock around it. Ours since registrar.cpp.
using FreeFn = int (void*);

// 0x00664CC0 -- unregister a raw subscription ID; cdecl, one word.

// 0x004CA430 -- the registry takes the object off itself. Ours since
// msvc/liststeps.cpp.

// 0x004E6560 and 0x004E7410 -- the members of two of these classes, ours since
// audio/carsfxleaves.cpp.
using MemberDtorFn = void NFS_THISCALL(void*);

// The tail four of the five share.
inline void UnregisterAndClose(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008983E8);
    ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(self);
    At<unsigned>(self, 0x0) = NFS_AT(soundObjectBaseDispatch);
}

// The member block at +0x28, given up. The slot is cleared by the caller,
// because 0x004F6750 clears a second one straight after it and 0x004F5A80
// does not.
inline void ReleaseMemberBlock(void* member) {
    void* const inner = *static_cast<void**>(member);
    if (inner != nullptr) {
        ::nfs::CodeAt<LockedFn>(0x00831782u)(inner);
    }
    ::nfs::Named<::nfs::audio::RegisterUnderMutexFn>(&::nfs::audio::RegisterUnderMutex)(member);
}

}  // namespace

// 0x004F5A80. thiscall, no stack arguments, bare `ret`. The member block at
// +0x28, the byte at +0x08 cleared whether there was a block or not, and the
// tail.

// 0x004F6750. thiscall, no stack arguments, bare `ret`. The same as the one
// above but for two slots cleared instead of a byte -- and both of them are
// cleared outside the test, so the second is cleared even when there was no
// block to release.
void NFS_THISCALL Destruct_4f6750(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00899664, 0x1d8);

    void* const member = At<void*>(self, 0x28);
    if (member != nullptr) {
        ReleaseMemberBlock(member);
    }

    At<void*>(self, 0x28) = nullptr;
    At<unsigned>(self, 0x30) = 0u;
    UnregisterAndClose(self);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f6750, nfs::audio::Destruct_4f6750);
NFS_DIAGNOSTIC_CODE(0x004f6750, nfs::audio::Destruct_4f6750);
