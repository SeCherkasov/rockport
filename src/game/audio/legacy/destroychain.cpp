#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



// DestroyChain, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005D0370, FastMem::Free on the pool at 0x00925B30: thiscall,
// `ret 0xc`.
void PoolFree(void* block, unsigned size) {
    ::nfs::memory::FastMemFree(::nfs::memory::kFastMem,
                                       block, size, nullptr);
}

}  // namespace

// ---------------------------------------------------------------------------
// Destructors of three containers under the base vtable 0x008967FC: the
// vtable goes in, the list at +0x04 is cleared by `Clear` (thiscall) and
// its head node of `Node` bytes goes back to the pool, +0x08 cleared.
// Thiscall, bare `ret`.
//   0x0070F7B0, 48 bytes: 0x00705390, twenty-four-byte nodes.
template <unsigned Clear, unsigned Node>
void NFS_THISCALL DestroyChain(void* self) {
    unsigned char* const list = static_cast<unsigned char*>(self) + 0x4;
    At<unsigned>(self, 0x0) = NFS_AT(soundObjectBaseDispatch);
    using ClearFn = void NFS_THISCALL(void* self);
    ::nfs::CodeAt<ClearFn>(Clear)(list);
    void* const head = At<void*>(list, 0x4);
    if (head != nullptr) {
        PoolFree(head, Node);
    }
    At<void*>(list, 0x4) = nullptr;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070f7b0,
            nfs::audio::DestroyChain<0x00705390u, 0x18u>);
NFS_DIAGNOSTIC_CODE(0x0070f7b0,
            nfs::audio::DestroyChain<0x00705390u, 0x18u>);
