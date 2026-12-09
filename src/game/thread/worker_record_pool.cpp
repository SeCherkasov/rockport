#include "game/thread/worker_record_pool.h"
#include "game/thread/worker_task.h"
#include "game/memory/runtime_memory.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::thread {
namespace {
constexpr unsigned kRecordCount = 32;
struct __attribute__((may_alias)) RecordStorage {
    WorkerTaskRecord records[kRecordCount];
    unsigned flags[kRecordCount];
};
static_assert(offsetof(RecordStorage, flags) == 0x380);
static_assert(sizeof(RecordStorage) == 0x400);

constinit RecordStorage workerRecords{};

RecordStorage& Storage() {
    return workerRecords;
}

WorkerTaskRecord* __attribute__((noipa)) DeleteIncoming(
    WorkerTaskRecord* record, const volatile unsigned* actualFlags) {
    WorkerRecordPool::Close(record);
    if ((*actualFlags & 1u) != 0) memory::runtime::Release(record);
    return record;
}
}  // namespace

WorkerTaskRecord* NFS_THISCALL WorkerRecordPool::Initialize(WorkerTaskRecord* record) {
    record->handle = nullptr;
    record->state = WorkerTaskState::Ready;
    record->result = 0;
    record->references = 0;
    return record;
}

int NFS_THISCALL WorkerRecordPool::AddReference(WorkerTaskRecord* record) {
    return static_cast<int>(__atomic_fetch_add(&record->references, 1u, __ATOMIC_SEQ_CST));
}

WorkerTaskRecord* WorkerRecordPool::FindByHandle(void* volatile handle) {
    WorkerTaskRecord* cursor = Opaque(&Storage().records[0]);
    unsigned offset = 0;
    while (cursor->handle != handle) {
        offset += sizeof(WorkerTaskRecord);
        ++cursor;
        if (offset >= sizeof(RecordStorage::records)) return nullptr;
    }
    return cursor;
}

WorkerTaskRecord* WorkerRecordPool::Acquire() {
    RecordStorage& storage = Storage();
    for (unsigned index = 0; index < kRecordCount; ++index) {
        if (__sync_val_compare_and_swap(&storage.flags[index], 0u, 1u) == 0)
            return &storage.records[index];
    }
    auto* const record = static_cast<WorkerTaskRecord*>(
        memory::runtime::Allocate(sizeof(WorkerTaskRecord)));
    if (record != nullptr) Initialize(record);
    return record;
}

void* WorkerRecordPool::Recycle(WorkerTaskRecord* record) {
    RecordStorage& storage = Storage();
    const unsigned address = reinterpret_cast<unsigned>(record);
    const unsigned first = reinterpret_cast<unsigned>(&storage.records[0]);
    const unsigned end = reinterpret_cast<unsigned>(&storage.flags[0]);
    if (address >= first && address < end) {
        // Native accepts any byte address inside the records region, including
        // an unaligned one. Divide the byte distance rather than pointers.
        const unsigned index = (address - first) / sizeof(WorkerTaskRecord);
        unsigned* const flag = &storage.flags[index];
        __sync_lock_test_and_set(flag, 0u);
        return flag;
    }
    return record == nullptr ? nullptr : Delete(record, 1u);
}

unsigned NFS_THISCALL WorkerRecordPool::Release(WorkerTaskRecord* record) {
    unsigned* const references = const_cast<unsigned*>(&record->references);
    __sync_fetch_and_sub(references, 1u);
    if (__sync_fetch_and_add(references, 0u) != 0)
        return reinterpret_cast<unsigned>(references);
    Delete(record, 0u);
    return reinterpret_cast<unsigned>(Recycle(record));
}

int NFS_THISCALL WorkerRecordPool::Close(WorkerTaskRecord* record) {
    void* const handle = record->handle;
    return handle == nullptr ? 0 : platform::CloseHandle(handle);
}

WorkerTaskRecord* NFS_THISCALL WorkerRecordPool::Delete(WorkerTaskRecord*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DeleteIncoming) : "memory");
}

}  // namespace nfs::thread

NFS_BIND_CODE(0x008354ef, nfs::thread::WorkerRecordPool::Initialize);
NFS_BIND_CODE(0x00835321, nfs::thread::WorkerRecordPool::FindByHandle);
NFS_DIAGNOSTIC_CODE(0x00835321, nfs::thread::WorkerRecordPool::FindByHandle);
NFS_DIAGNOSTIC_CODE(0x008354ef, nfs::thread::WorkerRecordPool::Initialize);
NFS_BIND_CODE(0x008354ff, nfs::thread::WorkerRecordPool::AddReference);
NFS_DIAGNOSTIC_CODE(0x008354ff, nfs::thread::WorkerRecordPool::AddReference);
NFS_BIND_CODE(0x008355b2, nfs::thread::WorkerRecordPool::Acquire);
NFS_DIAGNOSTIC_CODE(0x008355b2, nfs::thread::WorkerRecordPool::Acquire);
NFS_BIND_CODE(0x00835600, nfs::thread::WorkerRecordPool::Recycle);
NFS_DIAGNOSTIC_CODE(0x00835600, nfs::thread::WorkerRecordPool::Recycle);
NFS_BIND_CODE(0x0083563c, nfs::thread::WorkerRecordPool::Release);
NFS_DIAGNOSTIC_CODE(0x0083563c, nfs::thread::WorkerRecordPool::Release);
NFS_BIND_CODE(0x00835344, nfs::thread::WorkerRecordPool::Close);
NFS_DIAGNOSTIC_CODE(0x00835344, nfs::thread::WorkerRecordPool::Close);
NFS_BIND_CODE(0x008358c4, nfs::thread::WorkerRecordPool::Delete);
NFS_DIAGNOSTIC_CODE(0x008358c4, nfs::thread::WorkerRecordPool::Delete);
