#include "game/sim/schedule.h"
#include "core/hook.h"

#include "game/containers/linked_list.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/schedule_list_growth.h"

#include <new>

namespace nfs::sim {
namespace {

// The native reset and destructor use distinct release entry points. Both
// detach the ring before releasing nodes and reload the sentinel each time.
template <bool Pooled>
void ClearNodes(ScheduleList* list) {
    auto* const fields = static_cast<volatile ScheduleList*>(list);
    ScheduleNode* sentinel = fields->sentinel;
    ScheduleNode* node = static_cast<volatile ScheduleNode*>(sentinel)->next;
    static_cast<volatile ScheduleNode*>(sentinel)->next = sentinel;
    sentinel = fields->sentinel;
    static_cast<volatile ScheduleNode*>(sentinel)->previous = sentinel;
    fields->size = 0;
    while (node != fields->sentinel) {
        ScheduleNode* const next = static_cast<volatile ScheduleNode*>(node)->next;
        if constexpr (Pooled) {
            memory::PoolFree(node, sizeof(ScheduleNode), nullptr);
        } else {
            memory::FastMemFree(memory::kFastMem, node,
                                sizeof(ScheduleNode), nullptr);
        }
        node = next;
    }
}

}  // namespace

ScheduleNode* ScheduleList::CreateSentinel() {
    return static_cast<ScheduleNode*>(
        containers::NodeList::CreateSentinel(sizeof(ScheduleNode)));
}

ScheduleNode* ScheduleList::CreateNode(ScheduleNode* next,
                                      ScheduleNode* previous,
                                      const void* request) {
    void* const storage = memory::PoolAlloc(sizeof(ScheduleNode), nullptr);
    if (storage == nullptr) {
        return nullptr;
    }
    auto* const node = ::new (storage) ScheduleNode;
    auto* const fields = static_cast<volatile ScheduleNode*>(node);
    fields->next = next;
    fields->previous = previous;
    const auto* const source = static_cast<const unsigned char*>(request);
    auto* const destination = reinterpret_cast<unsigned char*>(node) + 8u;
    for (unsigned index = 0; index != 5; ++index) {
        // Keep indeterminate request bytes as representation, not a C++ value.
        // The barrier keeps five forward DWORD copies interleaved under aliasing.
        __builtin_memcpy(destination + index * 4u, source + index * 4u, 4u);
        asm volatile("" : : : "memory");
    }
    return node;
}

ScheduleList* ScheduleList::Initialize() {
    auto* const fields = static_cast<volatile ScheduleList*>(this);
    fields->sentinel = CreateSentinel();
    fields->size = 0;
    return this;
}

unsigned ScheduleList::Grow(unsigned count) {
    return detail::GrowTaskList(
        &static_cast<volatile ScheduleList*>(this)->size, count, 0x0cccccccu);
}

unsigned ScheduleList::InsertBefore(ScheduleNode* where, const void* request) {
    ScheduleNode* const previous =
        static_cast<volatile ScheduleNode*>(where)->previous;
    ScheduleNode* const node = CreateNode(where, previous, request);
    // Native has no node-allocation credit while Grow can fail.
    const unsigned result = Grow(1);
    static_cast<volatile ScheduleNode*>(where)->previous = node;
    ScheduleNode* const linkedPrevious =
        static_cast<volatile ScheduleNode*>(node)->previous;
    static_cast<volatile ScheduleNode*>(linkedPrevious)->next = node;
    return result;
}

unsigned ScheduleList::Append(const void* request) {
    ScheduleNode* const sentinel =
        static_cast<volatile ScheduleList*>(this)->sentinel;
    return InsertBefore(sentinel, request);
}

void ScheduleList::Erase(ScheduleNode* node) {
    auto* const fields = static_cast<volatile ScheduleList*>(this);
    if (node == fields->sentinel) {
        return;
    }
    auto* const links = static_cast<volatile ScheduleNode*>(node);
    ScheduleNode* const previous = links->previous;
    ScheduleNode* const next = links->next;
    static_cast<volatile ScheduleNode*>(previous)->next = next;
    ScheduleNode* const freshNext = links->next;
    ScheduleNode* const freshPrevious = links->previous;
    static_cast<volatile ScheduleNode*>(freshNext)->previous = freshPrevious;
    memory::FastMemFree(memory::kFastMem, node, sizeof(ScheduleNode), nullptr);
    fields->size = fields->size - 1u;
}

void ScheduleList::ClearForReset() {
    ClearNodes<false>(this);
}

void ScheduleList::ClearForDestroy() {
    ClearNodes<true>(this);
}

void ScheduleList::ReleaseSentinel() {
    auto* const fields = static_cast<volatile ScheduleList*>(this);
    ScheduleNode* const sentinel = fields->sentinel;
    if (sentinel != nullptr) {
        memory::FastMemFree(memory::kFastMem, sentinel,
                            sizeof(ScheduleNode), nullptr);
    }
    fields->sentinel = nullptr;
}

ScheduleNode* NFS_STDCALL ScheduleList::CreateNodeStorage(
    ScheduleNode* next, ScheduleNode* previous, const void* request) {
    // Borrow the ingress homes; allocation precedes every value read.
    return CreateNodeBorrowed(&next, &previous, &request);
}

ScheduleNode* ScheduleList::CreateNodeBorrowed(
    ScheduleNode* const volatile* nextCell,
    ScheduleNode* const volatile* previousCell,
    const void* const volatile* requestCell) {
    void* const storage = memory::PoolAlloc(sizeof(ScheduleNode), nullptr);
    if (storage == nullptr) {
        return nullptr;
    }
    auto* const node = ::new (storage) ScheduleNode;
    auto* const fields = static_cast<volatile ScheduleNode*>(node);
    ScheduleNode* const previous = *previousCell;
    ScheduleNode* const next = *nextCell;
    fields->next = next;
    fields->previous = previous;
    const void* const request = *requestCell;
    // Preserve all five representation words, including unknown request bytes.
    typedef unsigned Word __attribute__((may_alias));
    const auto* const source = static_cast<const volatile Word*>(request);
    auto* const destination = reinterpret_cast<volatile Word*>(&fields->handlerId);
    for (unsigned index = 0; index != 5; ++index) {
        destination[index] = source[index];
    }
    return node;
}

template <unsigned Identity>
ScheduleList* NFS_THISCALL ScheduleList::InitializeStorage(ScheduleList* list) {
    return list->Initialize();
}

unsigned NFS_THISCALL ScheduleList::GrowStorage(ScheduleList* list,
                                              unsigned count) {
    return list->Grow(count);
}

unsigned NFS_THISCALL ScheduleList::InsertStorage(
    ScheduleList* list, ScheduleNode* where, const void* request) {
    return list->InsertBefore(where, request);
}

unsigned NFS_THISCALL ScheduleList::AppendStorage(ScheduleList* list,
                                                const void* request) {
    return list->Append(request);
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x00635150, nfs::sim::ScheduleList::CreateSentinel);
NFS_DIAGNOSTIC_CODE(0x00635150, nfs::sim::ScheduleList::CreateSentinel);
NFS_BIND_CODE(0x006353B0, nfs::sim::ScheduleList::CreateNodeStorage);
NFS_DIAGNOSTIC_CODE(0x006353B0, nfs::sim::ScheduleList::CreateNodeStorage);
NFS_BIND_CODE(0x00644680, nfs::sim::ScheduleList::InitializeStorage<0x00644680>);
NFS_DIAGNOSTIC_CODE(0x00644680, nfs::sim::ScheduleList::InitializeStorage<0x00644680>);
NFS_BIND_CODE(0x00644DC0, nfs::sim::ScheduleList::InitializeStorage<0x00644DC0>);
NFS_DIAGNOSTIC_CODE(0x00644DC0, nfs::sim::ScheduleList::InitializeStorage<0x00644DC0>);
NFS_BIND_CODE(0x00645D80, nfs::sim::ScheduleList::InitializeStorage<0x00645D80>);
NFS_DIAGNOSTIC_CODE(0x00645D80, nfs::sim::ScheduleList::InitializeStorage<0x00645D80>);
NFS_BIND_CODE(0x00646430, nfs::sim::ScheduleList::GrowStorage);
NFS_DIAGNOSTIC_CODE(0x00646430, nfs::sim::ScheduleList::GrowStorage);
NFS_BIND_CODE(0x00646C20, nfs::sim::ScheduleList::InsertStorage);
NFS_DIAGNOSTIC_CODE(0x00646C20, nfs::sim::ScheduleList::InsertStorage);
NFS_BIND_CODE(0x00647660, nfs::sim::ScheduleList::AppendStorage);
NFS_DIAGNOSTIC_CODE(0x00647660, nfs::sim::ScheduleList::AppendStorage);
