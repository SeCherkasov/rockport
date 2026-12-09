#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/audio/legacy/audiomem.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Two destructors of objects that hold one block out of the audio pool at
// 0x00912840, and both of them turn on the same bit.
//
// The bit is the low one of the flag word -- at +0x10 in the first object and
// at +0x28 in the second -- and it says the block is not this object's to give
// up. Set, the block is left alone; clear, it goes back to the pool and its
// slot and length are cleared with it. Either way the flag word ends up
// holding that one bit and nothing else.
//
// The flag word is read as a byte for the test and written as a word, which is
// two types at one address; the write goes through ::nfs::StoreWord so that
// the byte read above it and the word read beside it are both obliged to see
// the same four bytes.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x004AC0E0, ours since audio/audiomem.cpp. The pool is handed over in ecx
// and never read -- the block header remembers where it came from -- but it is
// handed over because the original hands it over.
using FreeFn = void NFS_THISCALL(void* pool, void* block);


}  // namespace

// 0x00709A30. thiscall, no stack arguments, bare `ret`.
//
// The base vtable goes in first, before anything is looked at. Both arms clear
// the word at +0x0C and reduce the flags to their low bit; only the arm that
// owns the block clears +0x04 and +0x08 as well.
void NFS_THISCALL Destruct_709a30(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(soundObjectBaseDispatch);

    if ((At<unsigned char>(self, 0x10) & 1u) == 0u) {
        ::nfs::CodeAt<FreeFn>(0x004ac0e0u)(
            ::nfs::audio::kPool, At<void*>(self, 0x4));
        At<void*>(self, 0x4) = nullptr;
        At<unsigned>(self, 0x8) = 0u;
        At<unsigned>(self, 0xc) = 0u;
        ::nfs::StoreWord(self, 0x10, At<unsigned>(self, 0x10) & 1u);
        return;
    }

    At<unsigned>(self, 0xc) = 0u;
    ::nfs::StoreWord(self, 0x10, At<unsigned>(self, 0x10) & 1u);
}



}  // namespace nfs::audio

NFS_BIND_CODE(0x00709a30, nfs::audio::Destruct_709a30);
NFS_DIAGNOSTIC_CODE(0x00709a30, nfs::audio::Destruct_709a30);
