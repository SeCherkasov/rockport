#include "game/sim/scheduler.h"
#include "core/hook.h"

#include "game/containers/linked_list.h"
#include "game/memory/pools/fast_memory.h"
#include "game/sim/schedule_list_growth.h"

#include <new>

namespace nfs::sim {

SchedulerWorkerNode* SchedulerWorkerList::CreateSentinel() {
    return static_cast<SchedulerWorkerNode*>(
        containers::NodeList::CreateSentinel(sizeof(SchedulerWorkerNode)));
}

SchedulerWorkerNode* SchedulerWorkerList::CreateNode(
    SchedulerWorkerNode* next, SchedulerWorkerNode* previous, const void* worker) {
    return reinterpret_cast<SchedulerWorkerNode*>(
        containers::NodeList::CreateValueNode(next, previous, worker));
}

SchedulerWorkerList* SchedulerWorkerList::Initialize() {
    auto* const fields = static_cast<volatile SchedulerWorkerList*>(this);
    fields->sentinel = CreateSentinel();
    fields->size = 0;
    return this;
}

unsigned SchedulerWorkerList::Grow(unsigned count) {
    return detail::GrowTaskList(
        &static_cast<volatile SchedulerWorkerList*>(this)->size,
        count, 0x3fffffffu);
}

unsigned SchedulerWorkerList::InsertBefore(SchedulerWorkerNode* where,
                                          const void* worker) {
    SchedulerWorkerNode* const previous =
        static_cast<volatile SchedulerWorkerNode*>(where)->previous;
    SchedulerWorkerNode* const node = CreateNode(where, previous, worker);
    const unsigned result = Grow(1);
    static_cast<volatile SchedulerWorkerNode*>(where)->previous = node;
    SchedulerWorkerNode* const linkedPrevious =
        static_cast<volatile SchedulerWorkerNode*>(node)->previous;
    static_cast<volatile SchedulerWorkerNode*>(linkedPrevious)->next = node;
    return result;
}

unsigned SchedulerWorkerList::Append(const void* worker) {
    SchedulerWorkerNode* const sentinel =
        static_cast<volatile SchedulerWorkerList*>(this)->sentinel;
    return InsertBefore(sentinel, worker);
}

SchedulerWorkerNode* NFS_STDCALL SchedulerWorkerList::CreateNodeStorage(
    SchedulerWorkerNode* next, SchedulerWorkerNode* previous, const void* worker) {
    return CreateNodeBorrowed(&next, &previous, &worker);
}

SchedulerWorkerNode* SchedulerWorkerList::CreateNodeBorrowed(
    SchedulerWorkerNode* const volatile* nextCell,
    SchedulerWorkerNode* const volatile* previousCell,
    const void* const volatile* workerCell) {
    void* const storage =
        memory::FastMem::Global().Allocate(sizeof(SchedulerWorkerNode), nullptr);
    if (storage == nullptr) {
        return nullptr;
    }
    auto* const node = ::new (storage) SchedulerWorkerNode;
    auto* const fields = static_cast<volatile SchedulerWorkerNode*>(node);
    SchedulerWorkerNode* const next = *nextCell;
    SchedulerWorkerNode* const previous = *previousCell;
    fields->next = next;
    const void* const worker = *workerCell;
    fields->previous = previous;
    // Copy the payload word after the previous-link store, without narrowing.
    typedef unsigned Word __attribute__((may_alias));
    *reinterpret_cast<volatile Word*>(&fields->worker) =
        *static_cast<const volatile Word*>(worker);
    return node;
}

template <unsigned Identity>
SchedulerWorkerList* NFS_THISCALL SchedulerWorkerList::InitializeStorage(
    SchedulerWorkerList* list) {
    return list->Initialize();
}

unsigned NFS_THISCALL SchedulerWorkerList::GrowStorage(
    SchedulerWorkerList* list, unsigned count) {
    return list->Grow(count);
}

unsigned NFS_THISCALL SchedulerWorkerList::InsertStorage(
    SchedulerWorkerList* list, SchedulerWorkerNode* where, const void* worker) {
    return list->InsertBefore(where, worker);
}

unsigned NFS_THISCALL SchedulerWorkerList::AppendStorage(
    SchedulerWorkerList* list, const void* worker) {
    return list->Append(worker);
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006351A0, nfs::sim::SchedulerWorkerList::CreateSentinel);
NFS_DIAGNOSTIC_CODE(0x006351A0, nfs::sim::SchedulerWorkerList::CreateSentinel);
NFS_BIND_CODE(0x00635440, nfs::sim::SchedulerWorkerList::CreateNodeStorage);
NFS_DIAGNOSTIC_CODE(0x00635440, nfs::sim::SchedulerWorkerList::CreateNodeStorage);
NFS_BIND_CODE(0x006446D0, nfs::sim::SchedulerWorkerList::InitializeStorage<0x006446D0>);
NFS_DIAGNOSTIC_CODE(0x006446D0, nfs::sim::SchedulerWorkerList::InitializeStorage<0x006446D0>);
NFS_BIND_CODE(0x00644D40, nfs::sim::SchedulerWorkerList::InitializeStorage<0x00644D40>);
NFS_DIAGNOSTIC_CODE(0x00644D40, nfs::sim::SchedulerWorkerList::InitializeStorage<0x00644D40>);
NFS_BIND_CODE(0x00645D30, nfs::sim::SchedulerWorkerList::InitializeStorage<0x00645D30>);
NFS_DIAGNOSTIC_CODE(0x00645D30, nfs::sim::SchedulerWorkerList::InitializeStorage<0x00645D30>);
NFS_BIND_CODE(0x006464D0, nfs::sim::SchedulerWorkerList::GrowStorage);
NFS_DIAGNOSTIC_CODE(0x006464D0, nfs::sim::SchedulerWorkerList::GrowStorage);
NFS_BIND_CODE(0x00646C60, nfs::sim::SchedulerWorkerList::InsertStorage);
NFS_DIAGNOSTIC_CODE(0x00646C60, nfs::sim::SchedulerWorkerList::InsertStorage);
NFS_BIND_CODE(0x006476A0, nfs::sim::SchedulerWorkerList::AppendStorage);
NFS_DIAGNOSTIC_CODE(0x006476A0, nfs::sim::SchedulerWorkerList::AppendStorage);
