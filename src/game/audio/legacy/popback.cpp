#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



// PopBack, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0070B170, 48 bytes. thiscall, bare `ret`; called from 0x00712BF0. The
// node after the list head (+0x04; the link at +0x04) is unlinked, its
// twelve bytes go back to the pool at 0x00925B30 (FastMem::Free,
// 0x005D0370, thiscall, `ret 0xc`) and the count at +0x08 drops. An empty
// list is left alone.
void NFS_THISCALL PopBack_70b170(void* self) {
    void* const head = At<void*>(self, 0x4);
    void* const node = At<void*>(head, 0x4);
    if (node == head) {
        return;
    }
    At<void*>(At<void*>(node, 0x4), 0x0) = At<void*>(node, 0x0);
    At<void*>(At<void*>(node, 0x0), 0x4) = At<void*>(node, 0x4);
    ::nfs::memory::FastMemFree(::nfs::memory::kFastMem,
                                       node, 0xcu, nullptr);
    --At<unsigned>(self, 0x8);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070b170, nfs::audio::PopBack_70b170);
NFS_DIAGNOSTIC_CODE(0x0070b170, nfs::audio::PopBack_70b170);
