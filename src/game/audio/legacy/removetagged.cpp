#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/memory/audio_record_arena.h"
#include <cstdarg>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio
namespace nfs::sweep16 {
}  // namespace nfs::sweep16



// RemoveTagged, EA library unit 21.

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

// 0x00826799, 67 bytes. Removes the node tagged `tag` (halfword +0x18)
// from the list at +0x40 of voice record `index` (0x5C bytes at
// [0x009C2520]): unlinked (0x00824540), its release routine +0x04 run
// when set (cdecl, the node), and freed (0x0081EAE9). The list head is
// read without a null check, as in the original; a missing tag does
// nothing. cdecl, `ret`; the caller 0x00824FB3 ignores eax.
using Unlink826799Fn = void(void* chain, void* node);
using Release826799Fn = void(void* node);

void RemoveTagged_826799(int index, unsigned tag) {
    unsigned char* const chain =
        Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().recordTable)) + index * 0x5c + 0x40;
    void* node = At<void*>(chain, 0x0);
    while (At<unsigned short>(node, 0x18) != tag) {
        node = At<void*>(node, 0x8);
        if (node == nullptr) {
            return;
        }
    }
    ::nfs::CodeAt<Unlink826799Fn>(0x00824540u)(chain, node);
    Release826799Fn* const release = At<Release826799Fn*>(node, 0x4);
    if (release != nullptr) {
        release(node);
    }
    ::nfs::audio::AudioRecordArena::Release(reinterpret_cast<unsigned>(node));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00826799, nfs::audio::RemoveTagged_826799);
NFS_DIAGNOSTIC_CODE(0x00826799, nfs::audio::RemoveTagged_826799);
