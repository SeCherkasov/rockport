#include "game/audio/nodes/audio_node_list.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// The level of one output channel, set from outside: the object arrives in
// esi, which no calling convention says, so the entry is a TAKE thunk.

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

// 0x0081D5C5, 45 bytes. Stores the new level word at +0x08 (copied as an
// integer, as the original does), and unless the fade at +0x20 equals the
// resting value at 0x00890968 -- `test ah,0x44; jnp` leaves only an ordered
// "equal" out, so unordered goes on -- takes the node at +0x0C off the list
// at 0x009C1B5C and clears the fade. Object in esi, one stack word, cdecl,
// bare `ret`, no answer.

void SetChannelLevel_81d5c5Body(void* self, unsigned level) {
    At<unsigned>(self, 0x8) = level;
    if (!(At<float>(self, 0x20) == NFS_OBJ(sharedFloatZero))) {
        ::nfs::audio::AudioNodeList::Unlink(
            reinterpret_cast<void*>(NFS_AT(bss_009C1B5C)),
            static_cast<unsigned char*>(self) + 0xc);
        At<float>(self, 0x20) = 0.0f;
    }
}

}  // namespace

NFS_TAKE_ESI_CDECL_R(1, void, SetChannelLevel_81d5c5, (unsigned),
                     SetChannelLevel_81d5c5Body)

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081d5c5, nfs::audio::SetChannelLevel_81d5c5);
NFS_DIAGNOSTIC_CODE(0x0081d5c5, nfs::audio::SetChannelLevel_81d5c5);
