#include "game/memory/heap/general_heap.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"




// Unreferenced leaves that only give blocks back: two through the CRT
// wrapper 0x007C7250 (msvc/forwardone.cpp) and one through Heap_Free.

namespace nfs::memory {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007C7250 -- hands its word to 0x007C7290 with a flag of 1: cdecl, one
// word, `ret`.

// 0x00657D70, 18 bytes. With the byte at +0x19 set, the block at +0x20
// goes to 0x007C7250; nothing else. Nobody reads eax. Thiscall, no stack
// words, `ret`.
void NFS_THISCALL ReleaseOwned_657d70(void* self) {
    if (At<unsigned char>(self, 0x19u) != 0u) {
        ::nfs::memory::runtime::Release(At<void*>(self, 0x20u));
    }
}

// 0x0065AFD0, 25 bytes. The blocks at +0x00 and +0x04 go to 0x007C7250 in
// that order (the second word is read after the first call). Thiscall, no
// stack words, `ret`.
void NFS_THISCALL ReleasePair_65afd0(void* self) {
    ::nfs::memory::runtime::Release(At<void*>(self, 0x0u));
    ::nfs::memory::runtime::Release(At<void*>(self, 0x4u));
}

// 0x004655F0 -- Heap_Free: cdecl, one word, `ret`.

// 0x006CB670, 16 bytes. The block goes to Heap_Free, then `mov al,1`: the
// answer is true. A full word 1 here (nothing calls the body, so no reader
// depends on the upper bytes). Cdecl, one word, `ret`.
unsigned Free_6cb670(void* block) {
    ::nfs::memory::GeneralHeap::Free(block);
    return 1u;
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00657d70, nfs::memory::ReleaseOwned_657d70);
NFS_DIAGNOSTIC_CODE(0x00657d70, nfs::memory::ReleaseOwned_657d70);
NFS_BIND_CODE(0x0065afd0, nfs::memory::ReleasePair_65afd0);
NFS_DIAGNOSTIC_CODE(0x0065afd0, nfs::memory::ReleasePair_65afd0);
NFS_BIND_CODE(0x006cb670, nfs::memory::Free_6cb670);
NFS_DIAGNOSTIC_CODE(0x006cb670, nfs::memory::Free_6cb670);
