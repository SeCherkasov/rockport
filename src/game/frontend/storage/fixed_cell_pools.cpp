#include "game/frontend/storage/fixed_cell_pools.h"

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));

volatile Word& CountAt(void* block, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(block) + offset);
}

void* NextBlock(void* block) {
    return *reinterpret_cast<volatile Pointer*>(reinterpret_cast<unsigned>(block) + 4u);
}

__attribute__((always_inline)) inline unsigned TerminalReply() {
    unsigned bits;
    asm volatile("" : "=a"(bits) :: "memory");
    return bits;
}

// These providers remain void. Only the original entry's terminal register is
// captured, immediately after its last call; no result policy is introduced.
__attribute__((noipa)) unsigned GiveBackReply(void* list, void* item) {
    using GiveBack = void NFS_THISCALL(void*, void*);
    CodeAt<GiveBack>(0x0050d700u)(list, item);
    return TerminalReply();
}

__attribute__((noipa)) unsigned DeleteEmptyReply(FEFixedCellPool* self, void* block) {
    using RemoveNode = void NFS_THISCALL(FEFixedCellPool*, void*);
    CodeAt<RemoveNode>(0x005aef40u)(self, block);
    using DeleteBlock = void NFS_THISCALL(void*, unsigned);
    const unsigned table = CountAt(block, 0);
    auto* const target = *reinterpret_cast<DeleteBlock* const volatile*>(table);
    target(block, 1);
    return TerminalReply();
}
}  // namespace

unsigned FEFixedCellPool::ReleaseHeld(FEFixedCellPool* self, void* volatile* incomingItem,
                                      unsigned incomingEax, unsigned freeListOffset) {
    void* block = static_cast<volatile FEFixedCellPool*>(self)->firstBlock;
    if (block == nullptr) {
        return incomingEax;
    }
    // Native first tests the manager head, then reads its physical item word.
    void* const item = *incomingItem;
    const unsigned itemAddress = reinterpret_cast<unsigned>(item);
    do {
        const unsigned blockAddress = reinterpret_cast<unsigned>(block);
        if (itemAddress >= blockAddress + 0xcu &&
            itemAddress < blockAddress + freeListOffset) {
            const unsigned reply = GiveBackReply(
                reinterpret_cast<void*>(blockAddress + freeListOffset), item);
            const unsigned remaining = CountAt(block, freeListOffset + 0x10u) - 1u;
            CountAt(block, freeListOffset + 0x10u) = remaining;
            if (remaining == 0) {
                return DeleteEmptyReply(self, block);
            }
            return reply;
        }
        block = NextBlock(block);
    } while (block != nullptr);
    return itemAddress;
}

void NFS_THISCALL FEFixedCellPool::ReleaseKeys(FEFixedCellPool* self, void* item) {
    ReleaseKeysRaw(self, item);
}

void NFS_THISCALL FEFixedCellPool::ReleaseTracks(FEFixedCellPool* self, void* item) {
    ReleaseTracksRaw(self, item);
}

void NFS_THISCALL FEFixedCellPool::ReleaseObjects(FEFixedCellPool* self, void* item) {
    ReleaseObjectsRaw(self, item);
}

}  // namespace nfs::frontend
