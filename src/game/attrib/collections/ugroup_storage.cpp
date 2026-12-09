#include "game/attrib/collections/ugroup.h"

#include "core/hook.h"
#include "core/fill.h"
#include "game/memory/byte_memory.h"
#include "game/memory/heap/general_heap.h"
#include "game/attrib/original_data/objects.h"

namespace nfs::memory {
unsigned bGetMallocSize(const void*);
void* HeapAlloc(unsigned, unsigned);
void HeapFree(void*);
}

namespace nfs::attrib {
namespace {
using Word = unsigned __attribute__((may_alias));

unsigned AllocationFlags() {
    const unsigned live = *reinterpret_cast<const volatile Word*>(NFS_AT(bss_0091DD7C));
    return live != 0u ? 0x40u : 0u;
}

// Replace the shared block without caching its address across heap callbacks.
void ReplaceStorage(UGroup* group, unsigned bytes) {
    volatile UGroup& fields = *group;
    void* const replacement = ::nfs::Named<void*(unsigned, unsigned)>(
        &memory::HeapAlloc)(bytes, 0u);
    CopyBlock(replacement, reinterpret_cast<void*>(fields.recordBase), bytes);
    ::nfs::Named<void(void*)>(&memory::HeapFree)(
        reinterpret_cast<void*>(fields.recordBase));
    fields.recordBase = reinterpret_cast<unsigned>(replacement);
}

}  // namespace

// Native 5C7F30: one first-range hole, with second-range storage shifted up.
__attribute__((noipa, force_align_arg_pointer))
UGroupRecord* UGroup::AppendFirstSlot() {
    volatile UGroup& fields = *this;
    if (fields.recordBase == 0u) {
        void* const block = memory::GeneralHeap::Allocate(0x40u, AllocationFlags());
        fields.recordBase = reinterpret_cast<unsigned>(block);
    }
    const unsigned size = memory::bGetMallocSize(reinterpret_cast<void*>(fields.recordBase));
    const unsigned firstPacked = fields.packed;
    const unsigned second = fields.secondCount;
    const unsigned used = ((firstPacked >> 5) + second) << 4;
    if (size - used < 0x10u) {
        void* const grown = memory::GeneralHeap::Allocate(size + 0x40u, AllocationFlags());
        const void* const source = reinterpret_cast<void*>(fields.recordBase);
        CopyBlock(grown, source, used);
        // The copy may alias the header; native reloads the old block afterwards.
        memory::GeneralHeap::Free(reinterpret_cast<void*>(fields.recordBase));
        fields.recordBase = reinterpret_cast<unsigned>(grown);
    }
    const unsigned packed = fields.packed;
    const unsigned base = fields.recordBase;
    const unsigned secondCount = fields.secondCount;
    const unsigned hole = base + ((packed >> 5) << 4);
    if (secondCount != 0u) {
        memory::MoveBytes(reinterpret_cast<void*>(hole + 0x10u),
                          reinterpret_cast<void*>(hole), secondCount << 4);
    }
    // Native rereads the packed word after the overlapping move.
    const unsigned late = fields.packed & ~0x10u;
    fields.packed = ((late & ~0x1fu) + 0x20u) ^ (late & 0x1fu);
    return reinterpret_cast<UGroupRecord*>(hole);
}

// Native 5C80D0: measure current usage after the size query, then release slack.
__attribute__((noipa, force_align_arg_pointer))
void UGroup::ShrinkStorage() {
    volatile UGroup& fields = *this;
    void* const block = reinterpret_cast<void*>(fields.recordBase);
    if (block == nullptr) return;
    const unsigned size = ::nfs::Named<unsigned(const void*)>(
        &memory::bGetMallocSize)(block);
    const unsigned used = ((fields.packed >> 5) + fields.secondCount) * 16u;
    if (size <= used * 2u + 8u) return;
    // Native copies the slack too, rather than just the occupied records.
    ReplaceStorage(this, used + 0x40u);
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL UGroupShrinkStorage(UGroup* group) { group->ShrinkStorage(); }

__attribute__((noipa, force_align_arg_pointer))
UGroupRecord* NFS_THISCALL UGroupAppendFirstSlot(UGroup* group) {
    return group->AppendFirstSlot();
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x005c7f30, nfs::attrib::UGroupAppendFirstSlot);
NFS_DIAGNOSTIC_CODE(0x005c7f30, nfs::attrib::UGroupAppendFirstSlot);

NFS_BIND_CODE(0x005c80d0, nfs::attrib::UGroupShrinkStorage);
NFS_DIAGNOSTIC_CODE(0x005c80d0, nfs::attrib::UGroupShrinkStorage);
