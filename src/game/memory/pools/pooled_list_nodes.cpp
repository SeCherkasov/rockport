#include "game/memory/pools/pooled_list_nodes.h"

#include <bit>

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/memory/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
namespace {
SlotPool* volatile& Pool() {
    return *reinterpret_cast<SlotPool* volatile*>(NFS_AT(bss_0090E648));
}
volatile unsigned& Closing() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0090E64C));
}
} // namespace

void PooledListNodes::Initialize(unsigned count) {
    if (Pool() != nullptr) return;
    SlotPool* const pool = SlotPool::Create(12, count, NFS_AT(rdata_00894568), 0);
    if (pool == nullptr) {
        Pool() = nullptr;
        Closing() = 0;
        return;
    }
    SlotPoolManager::Current().Track(pool);
    Pool() = pool;
    Closing() = 0;
}

void PooledListNodes::RequestClose() {
    SlotPool* const pool = Pool();
    if (pool == nullptr) return;
    if (static_cast<volatile SlotPool*>(pool)->objects.count != 0) {
        Closing() = 1;
        return;
    }
    SlotPoolManager::Current().Destroy(pool);
    Pool() = nullptr;
}

void* PooledListNodes::Allocate() {
    if (Pool() == nullptr) Initialize(256);
    // Initialization can invoke the heap; fetch the published pool afterwards.
    return Pool()->Allocate();
}

void PooledListNodes::Release(void* node) {
    auto* const pool = static_cast<volatile SlotPool*>(Pool());
    const unsigned outstanding = static_cast<unsigned>(pool->objects.count);
    ObjPoolNode* const head = pool->objects.head;
    // Both reads precede the writes. The node and the published globals may
    // overlap, so use a raw-word publication and then re-read the pool.
    StoreWord(node, 0, head);
    pool->objects.head = static_cast<ObjPoolNode*>(node);
    pool->objects.count = std::bit_cast<int>(outstanding - 1u);
    if (Closing() != 0) RequestClose();
}

} // namespace nfs::memory

NFS_BIND_CODE(0x00466370, nfs::memory::PooledListNodes::Initialize);
NFS_DIAGNOSTIC_CODE(0x00466370, nfs::memory::PooledListNodes::Initialize);
NFS_BIND_CODE(0x004663d0, nfs::memory::PooledListNodes::RequestClose);
NFS_DIAGNOSTIC_CODE(0x004663d0, nfs::memory::PooledListNodes::RequestClose);
NFS_BIND_CODE(0x00466410, nfs::memory::PooledListNodes::Allocate);
NFS_DIAGNOSTIC_CODE(0x00466410, nfs::memory::PooledListNodes::Allocate);
NFS_BIND_CODE(0x00466440, nfs::memory::PooledListNodes::Release);
NFS_DIAGNOSTIC_CODE(0x00466440, nfs::memory::PooledListNodes::Release);
