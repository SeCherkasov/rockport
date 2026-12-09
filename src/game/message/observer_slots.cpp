#include "game/message/observer_slots.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/legacy/memory.h"
#include "game/message/observers/observer_list.h"
#include "core/hook.h"
#include "core/original.h"
#include <cstddef>
#include <new>

namespace nfs::message {
namespace {
struct HandlerTraits {
    using Value = ObserverHandlerRecord;
    static void* Allocate(unsigned size) { return memory::PoolAlloc(size, nullptr); }
    static void Free(void* block, unsigned size) { memory::PoolFree(block, size, nullptr); }
    static void Destroy(Value*) {}
    static void TooLong() { stl::ReportTooLong(); }
};

}  // namespace

struct ObserverSlotTableLayout {
    static_assert(offsetof(ObserverSlotTable, listeners_) == 0x00);
    static_assert(offsetof(ObserverSlotTable, handlers_) == 0x10);
    static_assert(offsetof(stl::TreeNode<ObserverHandlerRecord>, value) == 0x10);
    static_assert(offsetof(stl::TreeNode<ObserverHandlerRecord>, is_nil) == 0x29);
};

// 0x006656a0: the hash storage and handler index are owned together.
ObserverSlotTable::ObserverSlotTable()
    : listeners_{} {
    listeners_.Rehash(0x180u);
    stl::Init<HandlerTraits>(&handlers_);
}

// 0x00665720: release through the allocator current at destruction time.
ObserverSlotTable::~ObserverSlotTable() {
    stl::NodeOf<HandlerTraits>* ignored;
    stl::EraseRange<HandlerTraits>(
        &handlers_, &ignored, handlers_.head->left, handlers_.head);
    if (handlers_.head != nullptr) {
        memory::PoolFree(handlers_.head, sizeof(*handlers_.head), nullptr);
    }
    handlers_.head = nullptr;
    handlers_.size = 0;
    listeners_.Release();
}

ObserverList* ObserverSlotTable::FindListeners(unsigned eventLow, unsigned eventHigh) {
    return static_cast<ObserverList*>(listeners_.Find(eventLow, eventHigh));
}

void ObserverSlotTable::InsertListeners(unsigned eventLow, unsigned eventHigh,
                                      ObserverList* listeners) {
    listeners_.InsertAndRehash(eventLow, eventHigh, listeners);
}

// 0x006650a0: preserve lower_bound and hinted insertion into the handler index.
ObserverHandlerRecord* FindOrAddHandler(stl::Tree<ObserverHandlerRecord>* index,
                                      unsigned handler) {
    auto* bound = index->head;
    auto* node = bound->parent;
    while (node->is_nil == 0) {
        if (node->value.key < handler) {
            node = node->right;
        } else {
            bound = node;
            node = node->left;
        }
    }
    if (bound == index->head || handler < bound->value.key) {
        ObserverHandlerRecord record{};
        record.key = handler;
        stl::InsertHint<HandlerTraits>(index, &bound, bound, &record);
    }
    return &bound->value;
}

void ObserverSlotTable::PublishHandler(unsigned handler, unsigned eventLow,
                                     unsigned eventHigh, ObserverList* listeners,
                                     unsigned opaqueWord) {
    ObserverHandlerRecord* const record = FindOrAddHandler(&handlers_, handler);
    record->eventLow = eventLow;
    record->eventHigh = eventHigh;
    record->listeners = listeners;
    record->unk_14 = opaqueWord;
}

// 0x00664cc0. Capture the event key before the callback changes subscriptions;
// the original deliberately rereads the global owner on the empty-cell path.
void ObserverSlotTable::Unsubscribe(unsigned handler) {
    stl::NodeOf<HandlerTraits>* node;
    stl::Find<HandlerTraits>(&handlers_, &node, &handler);
    if (node == handlers_.head) return;

    ObserverList* const listeners = node->value.listeners;
    const unsigned eventLow = node->value.eventLow;
    const unsigned eventHigh = node->value.eventHigh;
    listeners->Remove(handler);
    if (listeners->Empty()) {
        ObserverSlotTable* const owner = ObserverSlots();
        owner->listeners_.Take(owner->listeners_.FindSlot(eventLow, eventHigh));
        listeners->ReleaseStorage();
        memory::PoolFree(listeners, sizeof(*listeners), nullptr);
    }
    stl::NodeOf<HandlerTraits>* ignored;
    stl::Erase<HandlerTraits>(&handlers_, &ignored, node);
}

void ObserverSlotTable::SetHandlerValue(unsigned handler, unsigned value) {
    stl::NodeOf<HandlerTraits>* node;
    stl::Find<HandlerTraits>(&handlers_, &node, &handler);
    if (node != handlers_.head) {
        node->value.listeners->SetHandlerValue(handler, static_cast<unsigned char>(value));
    }
}

void Unsubscribe(unsigned handler) {
    if (handler != 0) ObserverSlots()->Unsubscribe(handler);
}

void SetObserverHandlerValue(unsigned handler, unsigned value) {
    if (handler != 0) ObserverSlots()->SetHandlerValue(handler, value);
}

ObserverSlotTable* ObserverSlots() {
    return detail::publishedObserverSlots;
}

ObserverSlotTable* CreateObserverSlotTable() {
    void* const block = memory::runtime::Allocate(sizeof(ObserverSlotTable));
    auto* const table = block == nullptr ? nullptr : new (block) ObserverSlotTable;
    detail::publishedObserverSlots = table;
    return table;
}

void ReleaseObserverSlotTable() {
    ObserverSlotTable* const table = ObserverSlots();
    if (table != nullptr) {
        table->~ObserverSlotTable();
        memory::runtime::Release(table);
    }
    detail::publishedObserverSlots = nullptr;
}

// Address entries remain only for callers not yet migrated to the owner API.
ObserverSlotTable* NFS_THISCALL ConstructObserverSlots(ObserverSlotTable* storage) {
    return new (storage) ObserverSlotTable;
}

void NFS_THISCALL DestroyObserverSlots(ObserverSlotTable* table) {
    table->~ObserverSlotTable();
}

ObserverSlotTable* NFS_THISCALL DeleteObserverSlots(ObserverSlotTable* table, unsigned flags) {
    table->~ObserverSlotTable();
    if ((flags & 1u) != 0) memory::runtime::Release(table);
    return table;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x006657c0, nfs::message::CreateObserverSlotTable);
NFS_DIAGNOSTIC_CODE(0x006657c0, nfs::message::CreateObserverSlotTable);
NFS_BIND_CODE(0x006656a0, nfs::message::ConstructObserverSlots);
NFS_DIAGNOSTIC_CODE(0x006656a0, nfs::message::ConstructObserverSlots);
NFS_BIND_CODE(0x00665720, nfs::message::DestroyObserverSlots);
NFS_DIAGNOSTIC_CODE(0x00665720, nfs::message::DestroyObserverSlots);
NFS_BIND_CODE(0x00665820, nfs::message::DeleteObserverSlots);
NFS_DIAGNOSTIC_CODE(0x00665820, nfs::message::DeleteObserverSlots);
NFS_BIND_CODE(0x006661a0, nfs::message::ReleaseObserverSlotTable);
NFS_DIAGNOSTIC_CODE(0x006661a0, nfs::message::ReleaseObserverSlotTable);
NFS_BIND_CODE(0x00649ea0, nfs::message::ObserverSlots);
NFS_DIAGNOSTIC_CODE(0x00649ea0, nfs::message::ObserverSlots);
NFS_BIND_CODE(0x00664cc0, nfs::message::Unsubscribe);
NFS_DIAGNOSTIC_CODE(0x00664cc0, nfs::message::Unsubscribe);
NFS_BIND_CODE(0x0065fb50, nfs::message::SetObserverHandlerValue);
NFS_DIAGNOSTIC_CODE(0x0065fb50, nfs::message::SetObserverHandlerValue);

namespace nfs::stl {
void* NFS_THISCALL Subscript_6650a0(void* self, const unsigned* key) {
    auto* const index = static_cast<Tree<message::ObserverHandlerRecord>*>(self);
    return &message::FindOrAddHandler(index, *key)->eventLow;
}
}  // namespace nfs::stl
NFS_BIND_CODE(0x006650a0, nfs::stl::Subscript_6650a0);
NFS_DIAGNOSTIC_CODE(0x006650a0, nfs::stl::Subscript_6650a0);
