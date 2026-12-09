#include "game/attrib/vaults/gameplay_heap.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "core/original.h"
#include "game/memory/byte_memory.h"
#include "game/memory/heap/general_heap.h"

namespace nfs::stl {
template<class T>
unsigned* NFS_THISCALL MapIndex(TreeOf<T>* self, const unsigned* key);
}

namespace nfs::attrib {
namespace {
using BlockTree = stl::Tree<stl::Node18::Value>;
using BlockNode = stl::TreeNode<stl::Node18::Value>;

void ClearBlockIndex(BlockTree& map) {
    BlockTree::ReleaseSubtree<stl::Node18>(map.head->parent);
    BlockNode* head = map.head;
    head->parent = head;
    head = map.head;
    map.size = 0;
    head->left = head;
    head = map.head;
    head->right = head;
}
}

void* GameplayManager::AllocateStateBlock(unsigned key, unsigned size, bool zeroed) {
    BlockTree& map = zeroed ? tree_12c : tree_138;
    const unsigned shifted = key >> (field_60 & 31u);
    BlockNode* found = nullptr;
    map.Find<stl::Node18>(&found, &shifted);
    if (found != map.head) {
        auto* const block = reinterpret_cast<GameplayHeapBlock*>(found->value.rest[0]);
        if (size <= block->payloadBytes) {
            block->payloadBytes = size;
            return reinterpret_cast<void*>(reinterpret_cast<unsigned>(block) + 8u);
        }
        ForgetStateBlock(key);
    }

    const unsigned bytes = (size + 0x17u) & ~15u;
    for (unsigned attempt = 0; attempt < 2u; ++attempt) {
        const unsigned used = reinterpret_cast<unsigned>(scratchCurrent) - field_120 + bytes;
        if (used > field_128) {
            if (attempt != 0) {
                return nullptr;
            }
            CompactHeapBlocks();
        }
    }

    auto* const block = static_cast<GameplayHeapBlock*>(scratchCurrent);
    scratchCurrent = reinterpret_cast<void*>(reinterpret_cast<unsigned>(block) + bytes);
    if (zeroed) {
        memory::Fill(block, 0, bytes);
    }
    block->payloadBytes = size;
    block->rawKey = key;
    *stl::MapIndex<stl::Node18>(&map, &shifted) = reinterpret_cast<unsigned>(block);
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(block) + 8u);
}

void* GameplayManager::FindStateBlock(unsigned key) {
    const unsigned shifted = key >> (field_60 & 31u);
    for (unsigned pass = 0; pass < 2; ++pass) {
        BlockTree& map = pass == 0 ? tree_138 : tree_12c;
        BlockNode* found;
        map.Find<stl::Node18>(&found, &shifted);
        if (found != map.head) {
            return reinterpret_cast<void*>(found->value.rest[0] + 8u);
        }
    }
    return nullptr;
}

void GameplayManager::ForgetStateBlock(unsigned key) {
    const unsigned shifted = key >> (field_60 & 31u);
    for (unsigned which = 0; which < 2u; ++which) {
        BlockTree& map = which == 0 ? tree_138 : tree_12c;
        BlockNode* found;
        map.Find<stl::Node18>(&found, &shifted);
        if (found != map.head) {
            BlockNode* next;
            map.Erase<stl::Node18>(&next, found);
        }
    }
}

void GameplayManager::ClearUnzeroedStateBlocks() {
    ClearBlockIndex(tree_138);
    CompactHeapBlocks();
}

void GameplayManager::ReleaseStateArena() {
    ClearBlockIndex(tree_12c);
    ClearBlockIndex(tree_138);
    if (field_120 != 0) {
        memory::GeneralHeap::Free(reinterpret_cast<void*>(field_120));
    }
    // The base remains published after release, as in the original lifecycle.
    scratchCurrent = nullptr;
    field_128 = 0;
}

}  // namespace nfs::attrib
