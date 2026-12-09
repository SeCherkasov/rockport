#include "game/audio/mixer/mixer_lifecycle.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void SetScaled_8257bf(void* self, int value);
}  // namespace nfs::audio



// The per-member setter SetMembers_8235d9 (audio/voicehandlers.cpp) calls
// for every member index of a voice record.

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

// 0x008257BF: stores `value` * the float at 0x00897670 into +0x24 of the
// block. Cdecl, two words.
using ScaleInto61Fn = void(void* block, int value);

// 0x00826131, 33 bytes. The record `index` of the 0x5C-byte array the
// word at 0x009C2520 points at; when its block +0x4C is held, the block
// and `value` go to 0x008257BF. eax is left holding the block (0 when
// there is none). Cdecl, two words, `ret`.
void* SetMember_826131(int index, int value) {
    unsigned char* const record =
        Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().recordTable)) + index * 0x5c;
    void* const block = At<void*>(record, 0x4c);
    if (block != nullptr) {
        ::nfs::Named<ScaleInto61Fn>(&::nfs::audio::SetScaled_8257bf)(block, value);
    }
    return block;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00826131, nfs::audio::SetMember_826131);
NFS_DIAGNOSTIC_CODE(0x00826131, nfs::audio::SetMember_826131);
