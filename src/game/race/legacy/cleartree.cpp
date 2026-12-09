#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



// ClearTree, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
// 0x005D0370, FastMem_Free: thiscall on the pool, `ret 0xc`.

}  // namespace

// 0x005F2CD0: tree erase over [first, last), thiscall, `ret 0xc`; writes
// the iterator after the range at `result` and answers `result`.
using Erase5f7d40Fn = void** NFS_THISCALL(void* tree, void** result,
                                          void* first, void* last);

// 0x005F7D40 (tree at +0x4) and 0x005F8960 (tree at +0x10), 58 bytes each.
// The tree's clear: erases [leftmost, head) through 0x005F2CD0 into a
// one-word local, returns the 0x10-byte head node to gFastMem (0x00925B30)
// when there is one, and zeroes the head pointer and the size. Thiscall,
// bare `ret`.
template <unsigned Tree>
void NFS_THISCALL ClearTree_5f7d40(void* self) {
    void* const tree = static_cast<unsigned char*>(self) + Tree;
    void* const head = At<void*>(tree, 0x4u);
    void* after;
    ::nfs::CodeAt<Erase5f7d40Fn>(0x005f2cd0u)(tree, &after,
                                              At<void*>(head, 0x0u), head);
    void* const node = At<void*>(tree, 0x4u);
    if (node != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, node, 0x10u, nullptr);
    }
    At<void*>(tree, 0x4u) = nullptr;
    At<unsigned>(tree, 0x8u) = 0;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005f7d40, nfs::race::ClearTree_5f7d40<0x4u>);
NFS_DIAGNOSTIC_CODE(0x005f7d40, nfs::race::ClearTree_5f7d40<0x4u>);
NFS_BIND_CODE(0x005f8960, nfs::race::ClearTree_5f7d40<0x10u>);
NFS_DIAGNOSTIC_CODE(0x005f8960, nfs::race::ClearTree_5f7d40<0x10u>);
