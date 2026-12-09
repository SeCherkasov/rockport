#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"


namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00652B00 and 0x00652B10, both `jmp 0x7c7250`: cdecl, one word.

}  // namespace

// 0x00576140, 41 bytes. Frees the block at +0x3C through 0x00652B10 when
// there is one (the word is not cleared), then `self` with bit 0 of
// `flags`. Thiscall, one word, `ret 0x4`.
void* NFS_THISCALL Delete_576140(void* self, unsigned flags) {
    void* const block = At<void*>(self, 0x3c);
    if (block != nullptr) {
        ::nfs::memory::runtime::Release(block);
    }
    if ((flags & 1u) != 0u) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00576140, nfs::frontend::Delete_576140);
NFS_DIAGNOSTIC_CODE(0x00576140, nfs::frontend::Delete_576140);
