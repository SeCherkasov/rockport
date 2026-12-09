#include "game/memory/heap/general_heap.h"
#include "platform/imports.h"
#include "game/memory/pools/slotpool.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/memory/allocation/heap.h"

namespace nfs::memory {
namespace {

int AddWords(int value, unsigned amount) {
    return static_cast<int>(static_cast<unsigned>(value) + amount);
}

ObjPoolNode* NodeAt(SlotPool* block, unsigned offset) {
    return reinterpret_cast<ObjPoolNode*>(reinterpret_cast<unsigned>(block) + offset);
}

// Byte copies keep free-node writes allowed to alias the pool header.
void StoreNext(void* node, ObjPoolNode* next) {
    __builtin_memcpy(node, &next, sizeof(next));
    __asm__ volatile("" : : : "memory");
}

void* SlotOfIndex(SlotPool* pool, int index) {
    for (SlotPool* block = pool; block != nullptr; block = block->objects.nextBlock) {
        if (index >= 0 && index < block->blockSlots) {
            return NodeAt(block, 0x30u + static_cast<unsigned>(index) * pool->stride);
        }
        index = AddWords(index, 0u - static_cast<unsigned>(block->blockSlots));
    }
    return nullptr;
}

}  // namespace

void* ObjPool::TakeFreeFrom(ObjPool* pool) {
    const int taken = AddWords(pool->count, 1u);
    ObjPoolNode* const node = pool->head;
    if (node == nullptr) return nullptr;
    ObjPoolNode* const next = node->next;
    if (taken > pool->peak) pool->peak = taken;
    pool->head = next;
    pool->count = taken;
    return node;
}

ObjPool* ObjPool::ReleaseObjectTo(ObjPool* pool, void* block) {
    const int previousCount = pool->count;
    StoreNext(block, pool->head);
    pool->count = AddWords(previousCount, ~0u);
    // Publish the decremented count before the new free-list head.
    __asm__ volatile("" : : : "memory");
    pool->head = static_cast<ObjPoolNode*>(block);
    return pool;
}

ObjPool* ObjPool::ReleaseChainTo(ObjPool* pool, void* chain, ObjPoolNode** tail) {
    StoreNext(tail, nullptr);
    unsigned length = 0;
    for (auto* node = static_cast<ObjPoolNode*>(chain); node != nullptr; node = node->next) {
        ++length;
    }
    ObjPoolNode* const previousHead = pool->head;
    pool->count = AddWords(pool->count, 0u - length);
    StoreNext(tail, previousHead);
    pool->head = static_cast<ObjPoolNode*>(chain);
    return pool;
}

void* SlotPool::Allocate() {
    if (objects.head == nullptr && (static_cast<unsigned char>(objects.flags) & 1u) != 0) {
        Expand(blockSlots / 4 + 1);
    }
    const int taken = AddWords(objects.count, 1u);
    ObjPoolNode* const head = objects.head;
    if (head == nullptr) return nullptr;
    ObjPoolNode* const next = head->next;
    if (taken > objects.peak) objects.peak = taken;
    objects.count = taken;
    objects.head = next;
    if ((static_cast<unsigned char>(objects.flags) & 2u) != 0) {
        const int words = static_cast<int>(stride) >> 2;
        if (words > 0) ::nfs::FillWords(head, 0u, static_cast<unsigned>(words));
    }
    return head;
}

void SlotPool::Release(void* block) {
    StoreNext(block, objects.head);
    // Unlike ReleaseObject, this entry reads count AFTER storing the link.
    objects.count = AddWords(objects.count, ~0u);
    objects.head = static_cast<ObjPoolNode*>(block);
}

void SlotPool::RebuildFreeList() {
    for (SlotPool* block = this; block != nullptr; block = block->objects.nextBlock) {
        const int count = block->blockSlots;
        const unsigned stride = block->stride;
        block->objects.head = nullptr;
        if (count != 0) {
            ObjPoolNode* node = NodeAt(block, 0x30u);
            block->objects.head = node;
            for (int left = AddWords(count, ~0u); left > 0; --left) {
                auto* const next = reinterpret_cast<ObjPoolNode*>(
                    reinterpret_cast<unsigned>(node) + stride);
                StoreNext(node, next);
                node = next;
            }
            StoreNext(node, nullptr);
        }
    }
    objects.count = 0;
}

int SlotPool::IsFull() const {
    return objects.count == totalSlots ? 1 : 0;
}

void SlotPool::VerifyIntegrity() {
    using BadRead = int NFS_STDCALL(const void*, unsigned);
    for (ObjPoolNode* slot = objects.head; slot != nullptr; slot = slot->next) {
        const unsigned address = reinterpret_cast<unsigned>(slot);
        if ((address & 3u) != 0 ||
            (*reinterpret_cast<BadRead**>(NFS_IMPORT_AT(IsBadReadPtr)))(slot, 1u) != 0) {
            __asm__ volatile("int3");
            continue;
        }
        const unsigned size = stride;
        unsigned before = 0;
        bool found = false;
        SlotPool* block = this;
        do {
            const int index = static_cast<int>(
                (address - reinterpret_cast<unsigned>(block) - 0x30u) / size);
            if (index >= 0 && index < block->blockSlots) {
                found = static_cast<unsigned>(index) + before != ~0u;
                break;
            }
            before += static_cast<unsigned>(block->blockSlots);
            block = block->objects.nextBlock;
        } while (block != nullptr);
        if (!found) __asm__ volatile("int3");
    }
}

void* SlotPool::AllocatedSlot(int which) {
    auto* const map = static_cast<unsigned char*>(
        GeneralHeap::AllocateNamed(static_cast<unsigned>(totalSlots), nullptr, nullptr, 0));
    ::nfs::FillBlock(map, 0x01010101u, static_cast<unsigned>(totalSlots));
    for (ObjPoolNode* node = objects.head; node != nullptr; node = node->next) {
        const unsigned stride = this->stride;
        int index = -1;
        unsigned before = 0;
        for (SlotPool* block = this; block != nullptr; block = block->objects.nextBlock) {
            const int local = static_cast<int>(
                (reinterpret_cast<unsigned>(node) - reinterpret_cast<unsigned>(block) - 0x30u) / stride);
            if (local >= 0 && local < block->blockSlots) {
                index = static_cast<int>(static_cast<unsigned>(local) + before);
                break;
            }
            before += static_cast<unsigned>(block->blockSlots);
        }
        // An unclaimed free node deliberately writes map[-1], as at 465e60.
        map[index] = 0;
    }
    void* found = nullptr;
    const int count = totalSlots;
    for (int index = 0; index < count; ++index) {
        if (map[index] == 0) continue;
        if (which == 0) {
            found = SlotOfIndex(this, index);
            break;
        }
        which = AddWords(which, ~0u);
    }
    GeneralHeap::Free(map);
    return found;
}

void* NFS_THISCALL Malloc_465f70(void* self) { return static_cast<SlotPool*>(self)->Allocate(); }

// Borrow the cdecl pool once; the accepted thiscall entry owns the held receiver.
__attribute__((naked, noipa)) void* AllocateSlot(SlotPool*) {
    asm volatile("mov 4(%%esp), %%ecx\n\t"
                 "jmp %P0"
                 : : "i"(&Malloc_465f70) : "ecx", "memory");
}
void NFS_THISCALL Release_45f2e0(void* self, void* block) { static_cast<SlotPool*>(self)->Release(block); }
void NFS_THISCALL RebuildPoolChainBody(void* self) { static_cast<SlotPool*>(self)->RebuildFreeList(); }
// Unconverted callers may still consume ECX after the legacy entry.
NFS_KEEP_ECX_THISCALL_R(0, void, SlotPool_FlushSlotPool, (void*), RebuildPoolChainBody)
int NFS_THISCALL IsFull_45d320(void* self) { return static_cast<SlotPool*>(self)->IsFull(); }
void NFS_THISCALL VerifyIntegrity_45f250(void* self) { static_cast<SlotPool*>(self)->VerifyIntegrity(); }
void* NFS_THISCALL GetAllocatedSlot_465e60(void* self, int which) { return static_cast<SlotPool*>(self)->AllocatedSlot(which); }

}  // namespace nfs::memory

NFS_BIND_CODE(0x00463c70, nfs::memory::ObjPool::TakeFreeFrom);
NFS_DIAGNOSTIC_CODE(0x00463c70, nfs::memory::ObjPool::TakeFreeFrom);
NFS_BIND_CODE(0x00463ca0, nfs::memory::ObjPool::ReleaseObjectTo);
NFS_DIAGNOSTIC_CODE(0x00463ca0, nfs::memory::ObjPool::ReleaseObjectTo);
NFS_BIND_CODE(0x00463cc0, nfs::memory::ObjPool::ReleaseChainTo);
NFS_DIAGNOSTIC_CODE(0x00463cc0, nfs::memory::ObjPool::ReleaseChainTo);
NFS_BIND_CODE(0x00465f70, nfs::memory::Malloc_465f70);
NFS_DIAGNOSTIC_CODE(0x00465f70, nfs::memory::Malloc_465f70);
NFS_BIND_CODE(0x00466340, nfs::memory::AllocateSlot);
NFS_DIAGNOSTIC_CODE(0x00466340, nfs::memory::AllocateSlot);
NFS_BIND_CODE(0x0045f2e0, nfs::memory::Release_45f2e0);
NFS_DIAGNOSTIC_CODE(0x0045f2e0, nfs::memory::Release_45f2e0);
NFS_BIND_CODE(0x0045f170, nfs::memory::SlotPool_FlushSlotPool);
NFS_DIAGNOSTIC_CODE(0x0045f170, nfs::memory::SlotPool_FlushSlotPool);
NFS_BIND_CODE(0x0045d320, nfs::memory::IsFull_45d320);
NFS_DIAGNOSTIC_CODE(0x0045d320, nfs::memory::IsFull_45d320);
NFS_BIND_CODE(0x0045f250, nfs::memory::VerifyIntegrity_45f250);
NFS_DIAGNOSTIC_CODE(0x0045f250, nfs::memory::VerifyIntegrity_45f250);
NFS_BIND_CODE(0x00465e60, nfs::memory::GetAllocatedSlot_465e60);
NFS_DIAGNOSTIC_CODE(0x00465e60, nfs::memory::GetAllocatedSlot_465e60);
