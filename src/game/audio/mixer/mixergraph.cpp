#include "game/audio/mixer/nfsmixmapstate.h"
#include "game/audio/mixer/mixmap_callbacks.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/mixer/nfsmixmaster.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// 0x004F1F60, 213 bytes, thiscall, `ret 0x4` -- `this` in ecx (`mov esi,ecx`
// at 0x004F1F63) and one stack word the body never reads; MSVC left the
// parameter in place and the operand of the return is what proves it is there.
// Three callers -- 0x004D0610, 0x004D0D70, 0x004D1330 -- and none of them
// reads eax.
//
// It builds the mixer graph. The NFSMixMap lives at +0x28 and is re-read from
// the object on almost every turn, which is the original's order and is kept.
//
// The opening call is a real virtual one: `mov eax,[ecx]` at 0x004F1F6B is the
// first dereference and `call DWORD PTR [eax+0x4]` the second, so the object
// belongs in ecx. The table is 0x00898B9C, its slot one is 0x004E90A0, and
// that function has `ret 0x8` and reads its `this` from the first instruction,
// which settles the convention. It is handed +0x20 of the object and the map
// itself -- the map really is its own second argument, and 0x004E90A8 parks it
// in +0x50.
//
// Then thirteen slots are cached into +0x38..+0x68: slot i takes the map's
// own +0x04+4i as long as i is below the count at +0x04 of whatever +0x38 of
// the map points at, and a zero once it is not. That count comes from the
// argument the virtual call above just stored there.
//
// The second pass walks the same thirteen and calls 0x004F16F0 once per unit,
// re-reading the count at the bottom of every turn (0x004F1FBB): the count
// handed to the call is the one read on the previous turn, and a count that
// shrinks under the loop ends it.
//
// The third pass steps a byte offset from 0 to 0x34 -- thirteen slots again,
// but indexed in bytes, because both arrays it touches are indexed by the same
// offset: the counts at map+0x04 and the group pointers at map->+0x5C. Each
// group has its own array of 0x60-byte records at +0x5C, and every record gets
// 0x004E33B0 and then 0x004E3520. The original leaves the record in ecx across
// the first of those two calls -- it knew 0x004E33B0 does not write ecx -- and
// its raw compatibility entry preserves ECX. The typed calls below pass
// their subject explicitly.
//
// The tail marks the object ready at +0x34 and calls whatever the slot at
// 0x00914410 holds; that is a data slot, so it is read and called.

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

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

// Slot one of 0x00898B9C, thiscall with `ret 0x8`.
using AttachFn = void NFS_THISCALL(void* self, void* source, void* again);

// 0x004E90F0 NFSMixMap::AllocateMixerMemory, ours since audio/mixerbuffers.cpp;
// 0x004E9420 NFSMixMap::AllocateInputArrays, 0x004E9AB0 and 0x004E9960 are
// still the game's. All four are thiscall with a bare `ret`.
using MapStepFn = void NFS_THISCALL(void* map);


}  // namespace

void NFS_THISCALL NFSMixMaster_InitMixMap(void* self, void*) {
    auto* const nFSMixMaster = static_cast<NFSMixMaster*>(self);
    void* const map = nFSMixMaster->field_28;
    reinterpret_cast<AttachFn*>(VtableOf(map)[1])(map, nFSMixMaster->field_20,
                                                  map);
    NFSMixMap::AllocateWorkingBuffers(static_cast<NFSMixMap*>(nFSMixMaster->field_28));

    for (int slot = 0; slot < 13; ++slot) {
        void* const current = nFSMixMaster->field_28;
        void* const described = At<void*>(current, 0x38);
        At<void*>(self, 0x38 + static_cast<unsigned>(slot) * 4u) =
            slot < At<int>(described, 0x4)
                ? At<void*>(current, 0x4 + static_cast<unsigned>(slot) * 4u)
                : nullptr;
    }

    for (int slot = 0; slot < 13; ++slot) {
        const unsigned field = 0x38 + static_cast<unsigned>(slot) * 4u;
        int count = At<int>(self, field);
        if (count <= 0) {
            continue;
        }
        int index = 0;
        do {
            NFSMixMap::CreateMainMapState(static_cast<NFSMixMap*>(nFSMixMaster->field_28), slot,
                                                   count, index);
            count = At<int>(self, field);
            ++index;
        } while (index < count);
    }

    NFSMixMap::AllocateDistinctInputs(static_cast<NFSMixMap*>(nFSMixMaster->field_28));

    for (unsigned step = 0u; step < 0x34u; step += 4u) {
        int count = At<int>(nFSMixMaster->field_28, 0x4 + step);
        if (count <= 0) {
            continue;
        }
        int index = 0;
        unsigned offset = 0u;
        do {
            void* const current = nFSMixMaster->field_28;
            void* const group = At<void*>(At<void*>(current, 0x5c), step);
            void* const record =
                static_cast<unsigned char*>(At<void*>(group, 0x5c)) + offset;
            NFSMixMapState::CreateSubMixChannels(static_cast<NFSMixMapState*>(record));
            NFSMixMapState::CreateMasterMixChannels(static_cast<NFSMixMapState*>(record));
            count = At<int>(nFSMixMaster->field_28, 0x4 + step);
            ++index;
            offset += 0x60u;
        } while (index < count);
    }

    void* const finished = nFSMixMaster->field_28;
    NFSMixMap::InitializeStateChannels(static_cast<NFSMixMap*>(finished));
    NFSMixMap::ResolveWorkingInputs(static_cast<NFSMixMap*>(finished));

    nFSMixMaster->field_34 = 1;
    MixMapCallbacks::Slots().completeMixMap();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f1f60, nfs::audio::NFSMixMaster_InitMixMap);
NFS_DIAGNOSTIC_CODE(0x004f1f60, nfs::audio::NFSMixMaster_InitMixMap);
