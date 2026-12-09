#include "core/hook.h"
#include "game/audio/state/collection_key_pin.h"
#include "game/audio/state/engine_sound_registries.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// 0x004f3200: the owner walks out of the registry, and the key it held walks
// out with it if nobody else is holding it.
//
// Four tables take part, and they are told apart here only by their base and
// count words, because nothing in the image names them:
//
//   0x00914958 / base 0x0091495c / count 0x00914964 -- pairs of eight bytes,
//       {key, owner}. Every pair whose owner is us is erased; every pair whose
//       key is ours and whose owner is somebody else raises the flag that says
//       the key is still spoken for;
//   0x009147a4 / base 0x009147a8 / count 0x009147b0 -- a plain run of keys;
//   0x00914614 / base 0x00914618 / count 0x00914620 -- another run of keys,
//       and the first word of this one is also what the guard at the top
//       compares against;
//   0x00914660 / base 0x00914664 / count 0x0091466c -- pairs again, and here
//       it is the second word of the pair that carries the key.
//
// The erase in the first loop does not advance the cursor and re-reads the
// base afterwards: the container closes the gap under it, so the next pair
// arrives at the same place. That re-read is transcribed, not tidied away --
// the base is a word in the image and the erase is free to move it.

namespace nfs::array {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The three erases are the same member of three containers: `this` in ecx and
// the two ends on the stack, `ret 0x8`. All three are ours already, so the
// call is written `CodeAt`.
inline void EraseRange(unsigned container, unsigned target, void* first,
                       void* last) {
    CodeAt<void NFS_THISCALL(void*, void*, void*)>(target)(
        reinterpret_cast<void*>(container), first, last);
}

}  // namespace

// 0x004f3200, 334 bytes, cdecl (bare `ret`), one argument.
//
// Nothing happens at all unless the field at +0x228 of the owner is one or
// two; that guard is the first thing the body does and the early exit skips
// even the register saves.
void CSTATEMGR_CarState_DestroyCar(void* owner) {
    const unsigned kind = At<unsigned>(owner, 0x228);
    if (kind != 1u && kind != 2u) {
        return;
    }

    // 0x00452430 is ours; thiscall on owner+0x214, no stack arguments, and the
    // key comes back in eax.
    const unsigned key = ::nfs::attrib::HandleGetCollectionKey(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(&At<unsigned char>(owner, 0x214)));

    bool stillHeld = false;
    unsigned char* pairs = reinterpret_cast<unsigned char*>(::nfs::audio::AssignedSoundOwnerRegistry().data);
    unsigned char* cursor = pairs;
    while (cursor != pairs + static_cast<unsigned>(::nfs::audio::AssignedSoundOwnerRegistry().count) * 8u) {
        if (At<const void*>(cursor, 0x4) == owner) {
            EraseRange(NFS_ADDR(::nfs::audio::AssignedSoundOwnerRegistry()), CodeAddress(0x004eadf0u), cursor,
                       cursor + 8);
            pairs = reinterpret_cast<unsigned char*>(::nfs::audio::AssignedSoundOwnerRegistry().data);
            continue;
        }
        if (At<unsigned>(cursor, 0x0) == key) {
            stillHeld = true;
        }
        cursor += 8;
    }

    // The pin: while the byte at 0x008efa38 is set and the second run is not
    // empty, its leading key is kept whatever the pairs said.
    unsigned char* second = Global<unsigned char*>(NFS_ADDR(::nfs::audio::PickedEngineSoundKeys().data));
    if (Global<unsigned char>(::nfs::audio::CollectionKeyPinAddress()) != 0u &&
        Global<unsigned>(NFS_ADDR(::nfs::audio::PickedEngineSoundKeys().count)) != 0u &&
        At<unsigned>(second, 0x0) == key) {
        return;
    }
    if (stillHeld) {
        return;
    }

    unsigned char* first = Global<unsigned char*>(NFS_ADDR(::nfs::audio::PlacedEngineSoundKeys().data));
    unsigned char* firstEnd = first + Global<unsigned>(NFS_ADDR(::nfs::audio::PlacedEngineSoundKeys().count)) * 4u;
    unsigned char* found = first;
    while (found != firstEnd && At<unsigned>(found, 0x0) != key) {
        found += 4;
    }
    if (found != firstEnd) {
        EraseRange(NFS_ADDR(::nfs::audio::PlacedEngineSoundKeys()), CodeAddress(0x004eac70u), found, found + 4);
        second = Global<unsigned char*>(NFS_ADDR(::nfs::audio::PickedEngineSoundKeys().data));
    }

    unsigned char* secondEnd = second + Global<unsigned>(NFS_ADDR(::nfs::audio::PickedEngineSoundKeys().count)) * 4u;
    found = second;
    while (found != secondEnd && At<unsigned>(found, 0x0) != key) {
        found += 4;
    }
    if (found != secondEnd) {
        EraseRange(NFS_ADDR(::nfs::audio::PickedEngineSoundKeys()), CodeAddress(0x004eac70u), found, found + 4);
    }

    unsigned char* third = reinterpret_cast<unsigned char*>(::nfs::audio::EngineSoundPairRegistry().data);
    unsigned char* walk = third;
    while (walk != third + static_cast<unsigned>(::nfs::audio::EngineSoundPairRegistry().count) * 8u) {
        if (At<unsigned>(walk, 0x4) == key) {
            EraseRange(NFS_ADDR(::nfs::audio::EngineSoundPairRegistry()), CodeAddress(0x004eabd0u), walk, walk + 8);
            third = reinterpret_cast<unsigned char*>(::nfs::audio::EngineSoundPairRegistry().data);
            continue;
        }
        walk += 8;
    }
}

}  // namespace nfs::array

NFS_BIND_CODE(0x004f3200, nfs::array::CSTATEMGR_CarState_DestroyCar);
NFS_DIAGNOSTIC_CODE(0x004f3200, nfs::array::CSTATEMGR_CarState_DestroyCar);
