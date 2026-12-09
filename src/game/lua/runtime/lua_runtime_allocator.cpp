#include "game/lua/runtime/lua_runtime_buckets.h"

#include "core/fill.h"
#include "core/original.h"
#include "game/memory/heap/general_heap.h"
#include "game/memory/pools/fast_memory.h"

namespace nfs::stl {
void NFS_THISCALL ListIncsize_682140(void* self, unsigned count);
}

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) FreeBlock {
    void* next;
};
volatile FreeBlock* Free(void* block) {
    return static_cast<volatile FreeBlock*>(block);
}
volatile containers::RingLinks* Links(void* node) {
    return static_cast<volatile containers::RingLinks*>(node);
}
volatile RuntimeBlockNode* BlockNode(void* node) {
    return static_cast<volatile RuntimeBlockNode*>(node);
}

// 0x0061D350: map index keeps the lower-bound insertion hint and returns
// the existing slot, or a new slot initialized to a null free-list head.
void* volatile& BucketHead(RuntimeBuckets& tree, const unsigned* key) {
    RuntimeBucketNode* candidate = tree.head;
    for (auto* node = candidate->parent; node->is_nil == 0;) {
        if (node->value.key < *key) {
            node = node->right;
        } else {
            candidate = node;
            node = node->left;
        }
    }
    if (candidate != tree.head && !(*key < candidate->value.key)) {
        return candidate->value.freeHead;
    }
    const RuntimeBucketValue value{*key, nullptr};
    RuntimeBucketNode* inserted = nullptr;
    tree.InsertWithHint<RuntimeBucketTraits>(&inserted, candidate, &value);
    return inserted->value.freeHead;
}
}

void* LuaRuntime::Allocate(unsigned bytes) {
    auto& storage = *static_cast<volatile LuaRuntime*>(this);
    unsigned sizeClass = (bytes + 7u) >> 3;
    if (sizeClass != 0) {
        if (sizeClass < 16) {
            void* const block = storage.freeLists[sizeClass];
            if (block != nullptr) {
                void* const next = Free(block)->next;
                storage.freeLists[sizeClass] = next;
                return block;
            }
        } else {
            RuntimeBucketNode* found;
            // 0x00612AB0: find, returning the sentinel on a miss.
            buckets.Find<RuntimeBucketTraits>(&found, &sizeClass);
            if (found != storage.buckets.head) {
                void* const block = static_cast<volatile RuntimeBucketNode*>(found)->value.freeHead;
                void* const next = Free(block)->next;
                if (next != nullptr) {
                    BucketHead(buckets, &sizeClass) = next;
                } else {
                    RuntimeBucketNode* erased;
                    // 0x006197B0: erase the exhausted size class.
                    buckets.Erase<RuntimeBucketTraits>(&erased, found);
                }
                return block;
            }
        }
    }
    const unsigned used = storage.arenaUsed;
    const unsigned capacity = storage.arenaCapacity;
    const unsigned end = used + bytes;
    if (end < capacity) {
        void* const block = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(storage.arena) + used);
        const unsigned rounded = (end + 7u) & ~7u;
        storage.arenaUsed = rounded;
        if (rounded + 0x3000u > capacity) storage.allocationPressure = 1;
        return block;
    }
    storage.allocationPressure = 1;
    void* const block = memory::GeneralHeap::Allocate(bytes, 0x40);
    containers::RingLinks* const head = storage.externalBlocks.head;
    void* const previous = Links(head)->previous;
    void* value = block;
    auto* const node = containers::NodeList::CreateValueNode(head, previous, &value);
    // The generic size update omits the native length-error frame.
    stl::ListIncsize_682140(&externalBlocks, 1);
    Links(head)->previous = node;
    Links(Links(node)->previous)->next = node;
    return block;
}

void LuaRuntime::Release(void* block, unsigned bytes) {
    auto& storage = *static_cast<volatile LuaRuntime*>(this);
    if (storage.externalBlocks.size != 0) {
        containers::RingLinks* const head = storage.externalBlocks.head;
        void* node = Links(head)->next;
        while (node != head) {
            if (BlockNode(node)->block == block) {
                memory::GeneralHeap::Free(block);
                if (node != storage.externalBlocks.head) {
                    // Keep the two link copies interleaved when nodes overlap.
                    void* const previous = Links(node)->previous;
                    void* const next = Links(node)->next;
                    Links(previous)->next = next;
                    void* const freshNext = Links(node)->next;
                    void* const freshPrevious = Links(node)->previous;
                    Links(freshNext)->previous = freshPrevious;
                    memory::FastMem::Global().Free(node, sizeof(RuntimeBlockNode), nullptr);
                    storage.externalBlocks.size = storage.externalBlocks.size - 1u;
                }
                return;
            }
            node = Links(node)->next;
        }
    }
    unsigned sizeClass = (bytes + 7u) >> 3;
    if (sizeClass == 0) return;
    if (sizeClass < 16) {
        void* const head = storage.freeLists[sizeClass];
        Free(block)->next = head;
        storage.freeLists[sizeClass] = block;
        return;
    }
    void* const head = BucketHead(buckets, &sizeClass);
    Free(block)->next = head;
    BucketHead(buckets, &sizeClass) = block;
}

void* LuaRuntime::Reallocate(void* block, unsigned before, unsigned after) {
    void* made = nullptr;
    if (after != 0) {
        made = Allocate(after);
        if (block == nullptr) return made;
        CopyBlock(made, block, before < after ? before : after);
    }
    if (block != nullptr) Release(block, before);
    return made;
}
}  // namespace nfs::lua
