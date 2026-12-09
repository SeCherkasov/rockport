#include "game/frontend/scripts/fekeytrack.h"

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory



// Acquire, Allocate, NewNode, Same and others, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace


}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

using NodeFn_5c2080 = unsigned char* NFS_THISCALL(void* pool);

}  // namespace

// 0x005C2080, 22 bytes. Takes a node from the pool 0x0091DD3C
// (0x005C1D00) and clears its words +0x0C..+0x14. Cdecl, `ret`, answers
// the node.
unsigned char* Acquire_5c2080() {
    unsigned char* const node = ::nfs::CodeAt<NodeFn_5c2080>(0x005c1d00u)(
        reinterpret_cast<void*>(NFS_AT(bss_0091DD3C)));
    At<unsigned>(node, 0xcu) = 0u;
    At<unsigned>(node, 0x10u) = 0u;
    At<unsigned>(node, 0x14u) = 0u;
    return node;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005C3050, 34 bytes. Takes a node from the pool object at 0x91DD0C
// (0x5C1C40, thiscall) and clears its words +0x2C, +0x30, +0xC, +0x14,
// +0x18, +0x1C, +0x20 in that order; the node stays in eax and is
// answered. Cdecl, no arguments, `ret`.
void* NewNode_5c3050() {
    using AcquireFn = void* NFS_THISCALL(void* self);
    void* const node = ::nfs::CodeAt<AcquireFn>(0x005c1c40u)(
        reinterpret_cast<void*>(NFS_AT(bss_0091DD0C)));
    At<unsigned>(node, 0x2c) = 0;
    At<unsigned>(node, 0x30) = 0;
    At<unsigned>(node, 0xc) = 0;
    At<unsigned>(node, 0x14) = 0;
    At<unsigned>(node, 0x18) = 0;
    At<unsigned>(node, 0x1c) = 0;
    At<unsigned>(node, 0x20) = 0;
    return node;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005C5690, 30 bytes. Allocates `size` bytes on the general heap
// (Heap_Alloc 0x00465A70, cdecl, two words) with flags 0x40 when `high`
// is nonzero and 0 otherwise. cdecl, two words, bare `ret`.
using HeapAlloc5c5690Fn = void*(unsigned size, unsigned flags);

void* Allocate_5c5690(unsigned size, unsigned high) {
    const unsigned flags = high != 0 ? 0x40u : 0u;
    return ::nfs::Named<HeapAlloc5c5690Fn>(&::nfs::memory::HeapAlloc)(size, flags);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005C5C40, 17 bytes. One when the word at +0x00 equals +0x04 of the
// argument (`neg; sbb; inc` of their difference). Thiscall, one stack
// word, `ret 0x4`.
unsigned NFS_THISCALL Same_5c5c40(void* self, void* other) {
    return At<unsigned>(self, 0x0u) == At<unsigned>(other, 0x4u) ? 1u : 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005c2080, nfs::frontend::Acquire_5c2080);
NFS_DIAGNOSTIC_CODE(0x005c2080, nfs::frontend::Acquire_5c2080);
NFS_BIND_CODE(0x005c3050, nfs::frontend::NewNode_5c3050);
NFS_DIAGNOSTIC_CODE(0x005c3050, nfs::frontend::NewNode_5c3050);
NFS_BIND_CODE(0x005C5690, nfs::frontend::Allocate_5c5690);
NFS_DIAGNOSTIC_CODE(0x005C5690, nfs::frontend::Allocate_5c5690);
NFS_BIND_CODE(0x005c5c40, nfs::frontend::Same_5c5c40);
NFS_DIAGNOSTIC_CODE(0x005c5c40, nfs::frontend::Same_5c5c40);
