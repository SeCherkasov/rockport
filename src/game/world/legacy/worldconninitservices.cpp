#include "game/memory/pools/fast_memory.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "core/hook.h"
#include "game/world/effects/world_effect_connection.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// Construct, Create, Destroy, WorldConn_InitServices, zWorld2.obj.

namespace nfs::world {
namespace batchc5 {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005D29D0 / 0x005D0370, thiscall on the small-block pool at 0x00925B30,
// `ret 0x8` and `ret 0xC`.

// 0x0077A230 and 0x00772030, thiscall with nothing on the stack, bare `ret`:
// the two tree templates' node allocators, both of them ours already
// (nfs::containers::AllocateSentinel_77a230, nfs::containers::AllocateSentinel_772030).

const unsigned kPool = NFS_AT(fastMemoryPool);

void* Pool() { return reinterpret_cast<void*>(kPool); }

// The empty state of one of these trees: a nil node pointing at itself three
// ways, with the nil byte at +0x15 set. The original re-reads the head out of
// the container between every one of the three links rather than keeping it,
// and nothing in between can move it, so the two are the same writes.
void LinkNilToItself(void* container) {
    At<void*>(At<void*>(container, 0x04), 0x04) = At<void*>(container, 0x04);
    At<void*>(At<void*>(container, 0x04), 0x00) = At<void*>(container, 0x04);
    At<void*>(At<void*>(container, 0x04), 0x08) = At<void*>(container, 0x04);
}

}  // namespace batchc5

// 0x00789000, 146 bytes, thiscall, bare `ret` -- nothing on the stack, and the
// answer is `this` (`mov eax,edi` on both paths), which is what a constructor
// leaves. One caller, 0x007890C0.
//
// The object is three fields wide before the tree goes in: a flag byte at +0x00
// set to one, a pointer at +0x08, and a half-word at +0x0C. The tree itself is
// a twelve-byte block out of the small-block pool, and the pool answering null
// is a path the original has: the pointer at +0x08 is set to null and the
// object is handed back all the same.
void* NFS_THISCALL Construct_789000(void* self) {
    batchc5::At<unsigned char>(self, 0x00) = 1;
    batchc5::At<void*>(self, 0x08) = nullptr;
    batchc5::At<unsigned short>(self, 0x0c) = 0;

    void* const tree = ::nfs::memory::FastMemAlloc(
        static_cast<::nfs::memory::FastMem*>(batchc5::Pool()), 0xcu, nullptr);
    if (tree == nullptr) {
        batchc5::At<void*>(self, 0x08) = nullptr;
        return self;
    }

    void* const nil = ::nfs::containers::AllocateSentinel_77a230();
    batchc5::At<void*>(tree, 0x04) = nil;
    batchc5::At<unsigned char>(nil, 0x15) = 1;
    batchc5::LinkNilToItself(tree);
    batchc5::At<unsigned>(tree, 0x08) = 0;

    batchc5::At<void*>(self, 0x08) = tree;
    return self;
}

// 0x00789220, 105 bytes, cdecl, bare `ret`, one word in and the block back out.
// One caller, 0x0088D690.
//
// A 0x4C-byte record out of the pool, stood up by
// nfs::attrib::ConstructEmitterBinding_786a90 -- thiscall over two words -- and
// what that leaves in eax is the answer, not the block: they are the same
// pointer, and the original returns the constructor's word. The two arguments
// it is given are the description itself and the word at +0x04 of it, and the
// original reads that word before it asks the pool for anything.
void* Create_789220(void* description) {
    void* const inner = batchc5::At<void*>(description, 0x04);
    void* const record = ::nfs::memory::FastMemAlloc(
        static_cast<::nfs::memory::FastMem*>(batchc5::Pool()), 0x4cu, nullptr);
    if (record == nullptr) {
        return nullptr;
    }
    return WorldEffectConnection::Initialize(record, description, inner);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00789000, nfs::world::Construct_789000);
NFS_DIAGNOSTIC_CODE(0x00789000, nfs::world::Construct_789000);
NFS_BIND_CODE(0x00789220, nfs::world::Create_789220);
NFS_DIAGNOSTIC_CODE(0x00789220, nfs::world::Create_789220);
