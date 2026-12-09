#include "game/containers/partition_sort.h"
#include "game/attrib/vaults/gameplay_heap.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "game/memory/byte_memory.h"
#include "game/memory/runtime_memory.h"

namespace nfs::stl {
template<class T>
unsigned* NFS_THISCALL MapIndex(TreeOf<T>* self, const unsigned* key);
}

namespace nfs::attrib {

void GameplayManager::CompactHeapBlocks() {
    using Tree = stl::Tree<stl::Node18::Value>;
    using Node = stl::TreeNode<stl::Node18::Value>;

    const unsigned total = tree_12c.size + tree_138.size;
    GameplayHeapBlock* local[256];
    GameplayHeapBlock** blocks = local;
    if (total > 256u) {
        blocks = static_cast<GameplayHeapBlock**>(memory::runtime::Allocate(total * 4u));
    }

    unsigned filled = 0;
    Node* node = tree_12c.head->left;
    while (node != tree_12c.head) {
        blocks[filled++] = reinterpret_cast<GameplayHeapBlock*>(node->value.rest[0]);
        Tree::Next<stl::Node18>(&node);
    }

    node = tree_138.head->left;
    if (node != tree_138.head) {
        GameplayHeapBlock** cursor = blocks + filled;
        do {
            *cursor++ = reinterpret_cast<GameplayHeapBlock*>(node->value.rest[0]);
            Tree::Next<stl::Node18>(&node);
        } while (node != tree_138.head);
    }

    // Native LEA/SUB/SAR2 derives the signed sort budget from the wrapped
    // byte distance, rather than narrowing the original element count.
    const unsigned bytes = total * 4u;
    auto* const first = reinterpret_cast<unsigned char*>(blocks);
    auto* const last = reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(blocks) + bytes);
    nfs::containers::PartitionSort::SortGameplayRecords(first, last, static_cast<int>(bytes) >> 2);

    unsigned place = field_120;
    for (unsigned index = 0; index < total; ++index) {
        GameplayHeapBlock* const block = blocks[index];
        const unsigned span = block->StorageBytes();
        if (reinterpret_cast<unsigned>(block) != place) {
            memory::MoveBytes(reinterpret_cast<void*>(place), block, span);
            const auto* const moved = reinterpret_cast<const GameplayHeapBlock*>(place);
            const unsigned key = moved->rawKey >> (field_60 & 31u);
            for (unsigned which = 0; which < 2u; ++which) {
                Tree& map = which == 0 ? tree_138 : tree_12c;
                Node* found = nullptr;
                Node** const result = map.Find<stl::Node18>(&found, &key);
                if (*result != map.head) {
                    *stl::MapIndex<stl::Node18>(&map, &key) = place;
                }
            }
        }
        place += span;
    }

    if (blocks != local) {
        memory::runtime::Release(blocks);
    }
    scratchCurrent = reinterpret_cast<void*>(place);
}

}  // namespace nfs::attrib
