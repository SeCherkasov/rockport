#include "game/message/observers/observer_list.h"

#include "game/message/observers/subscription_storage.h"

#include "core/hook.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/xlen.h"
#include "platform/runtime_cleanup.h"
#include "game/message/original_data/objects.h"
#include <cstdint>
#include <new>

namespace nfs::message {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

int ByteSpan(const Subscription* first, const Subscription* last) {
    return static_cast<int>(reinterpret_cast<std::uintptr_t>(last) -
                            reinterpret_cast<std::uintptr_t>(first));
}

Subscription* Offset(Subscription* base, unsigned count) {
    return reinterpret_cast<Subscription*>(
        reinterpret_cast<std::uintptr_t>(base) + count * 0x24u);
}
}  // namespace

struct ObserverListLayout {
    static_assert(offsetof(ObserverList, begin_) == 0x04);
    static_assert(offsetof(ObserverList, end_) == 0x08);
    static_assert(offsetof(ObserverList, capacityEnd_) == 0x0c);
};

ObserverList* ObserverList::Construct(void* storage) {
    // Default initialization leaves the inherited allocator word untouched.
    auto* const list = new (storage) ObserverList;
    struct Construction {
        ObserverList* list;
        // Native unwind reads this state outside ordinary C++ control flow.
        volatile bool cleanup = false;
    } construction{list};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& operation = *static_cast<Construction*>(payload);
            operation.list->begin_ = nullptr;
            operation.list->end_ = nullptr;
            operation.list->capacityEnd_ = nullptr;
            operation.cleanup = true;
            operation.list->Reserve(8u);
            operation.cleanup = false;
        },
        [](void* payload) {
            auto& operation = *static_cast<Construction*>(payload);
            if (operation.cleanup) {
                operation.cleanup = false;
                operation.list->ReleaseStorage();
            }
        },
        &construction);
    return list;
}

void ObserverList::Reserve(unsigned capacity) {
    if (capacity > 0x071c71c7u) stl::ThrowVectorTooLong();
    const unsigned current = begin_ == nullptr
        ? 0u : static_cast<unsigned>(ByteSpan(begin_, capacityEnd_) / 0x24);
    if (current >= capacity) return;

    struct Reservation {
        ObserverList* list;
        unsigned capacity;
        Subscription* fresh = nullptr;
        volatile bool cleanup = false;
    } reservation{this, capacity};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& operation = *static_cast<Reservation*>(payload);
            ObserverList* const list = operation.list;
            if (operation.capacity != 0) {
                operation.fresh = static_cast<Subscription*>(
                    memory::PoolAlloc(operation.capacity * 0x24u, nullptr));
            }
            // The fresh run belongs to the cleanup only while copy is active.
            operation.cleanup = true;
            CopySubscriptions(list->begin_, list->end_, operation.fresh);
            Subscription* const previous = list->begin_;
            operation.cleanup = false;
            const unsigned size = previous == nullptr ? 0u
                : static_cast<unsigned>(ByteSpan(previous, list->end_) / 0x24);
            if (previous != nullptr) {
                const unsigned oldCapacity = static_cast<unsigned>(
                    ByteSpan(previous, list->capacityEnd_) / 0x24);
                memory::PoolFree(previous, oldCapacity * 0x24u, nullptr);
            }
            list->capacityEnd_ = Offset(operation.fresh, operation.capacity);
            list->end_ = Offset(operation.fresh, size);
            list->begin_ = operation.fresh;
        },
        [](void* payload) {
            auto& operation = *static_cast<Reservation*>(payload);
            if (operation.cleanup) {
                operation.cleanup = false;
                // The old allocator deallocate entry ignores a null block.
                if (operation.fresh != nullptr) {
                    memory::PoolFree(operation.fresh,
                                     operation.capacity * 0x24u, nullptr);
                }
            }
        },
        &reservation);
}

// 0x00665300 increments the count before either reserve or append can fail.
void ObserverList::Register(const Subscription& entry) {
    ++NFS_OBJ(bss_00925984);
    int size = 0;
    int capacity = 0;
    if (begin_ != nullptr) {
        size = ByteSpan(begin_, end_) / 0x24;
        capacity = ByteSpan(begin_, capacityEnd_) / 0x24;
    }
    if (size == capacity) {
        Reserve(static_cast<unsigned>(capacity) * 2u);
    }
    Append(entry);
}

// 0x00664dc0 copies all nine words, including padding, when there is room.
void ObserverList::Append(const Subscription& entry) {
    if (begin_ != nullptr &&
        static_cast<unsigned>(ByteSpan(begin_, end_) / 0x24) <
            static_cast<unsigned>(ByteSpan(begin_, capacityEnd_) / 0x24)) {
        Subscription* const last = end_;
        // Fill zeros +0x14 before copying, significant for overlapping input.
        ConstructSubscriptions(last, 1u, &entry);
        end_ = last + 1;
        return;
    }
    InsertCopies(end_, 1u, entry);
}

Subscription* ObserverList::InsertOne(Subscription* where,
                                       const Subscription& value) {
    const unsigned index = begin_ != nullptr && ByteSpan(begin_, end_) / 0x24 != 0
        ? static_cast<unsigned>(ByteSpan(begin_, where) / 0x24) : 0u;
    InsertCopies(where, 1u, value);
    return Offset(begin_, index);
}

Subscription* ObserverList::Erase(Subscription* where) {
    AssignSubscriptions(where + 1, end_, where);
    --end_;
    return where;
}

void ObserverList::InsertCopies(Subscription* where, unsigned count,
                                const Subscription& value) {
    // Input may alias the run that insertion will move or release.
    Subscription held;
    CopyWords(&held, &value, 9);
    const unsigned capacity = begin_ == nullptr ? 0u
        : static_cast<unsigned>(ByteSpan(begin_, capacityEnd_) / 0x24);
    if (count == 0) return;
    const unsigned size = begin_ == nullptr ? 0u
        : static_cast<unsigned>(ByteSpan(begin_, end_) / 0x24);
    constexpr unsigned maxSize = 0x071c71c7u;
    if (maxSize - size < count) stl::ThrowVectorTooLong();

    if (capacity < size + count) {
        unsigned wanted = maxSize - capacity / 2u < capacity
            ? 0u : capacity + capacity / 2u;
        if (wanted < size + count) wanted = size + count;
        struct Insertion {
            ObserverList* list;
            Subscription* where;
            const Subscription* value;
            unsigned count;
            unsigned capacity;
            Subscription* fresh = nullptr;
            volatile bool cleanup = false;
        } insertion{this, where, &held, count, wanted};
        platform::RunWithRuntimeCleanup(
            [](void* payload) {
                auto& operation = *static_cast<Insertion*>(payload);
                ObserverList* const list = operation.list;
                if (operation.capacity != 0) {
                    operation.fresh = static_cast<Subscription*>(
                        memory::PoolAlloc(operation.capacity * 0x24u, nullptr));
                }
                operation.cleanup = true;
                Subscription* const hole = CopySubscriptions(
                    list->begin_, operation.where, operation.fresh);
                ConstructSubscriptions(hole, operation.count, operation.value);
                CopySubscriptions(operation.where, list->end_,
                                  Offset(hole, operation.count));
                const unsigned filled = list->begin_ == nullptr ? operation.count
                    : static_cast<unsigned>(ByteSpan(list->begin_, list->end_) / 0x24)
                        + operation.count;
                operation.cleanup = false;
                if (list->begin_ != nullptr) {
                    const unsigned oldCapacity = static_cast<unsigned>(
                        ByteSpan(list->begin_, list->capacityEnd_) / 0x24);
                    memory::PoolFree(list->begin_, oldCapacity * 0x24u, nullptr);
                }
                list->capacityEnd_ = Offset(operation.fresh, operation.capacity);
                list->end_ = Offset(operation.fresh, filled);
                list->begin_ = operation.fresh;
            },
            [](void* payload) {
                auto& operation = *static_cast<Insertion*>(payload);
                if (operation.cleanup) {
                    operation.cleanup = false;
                    if (operation.fresh != nullptr) {
                        memory::PoolFree(operation.fresh,
                                         operation.capacity * 0x24u, nullptr);
                    }
                }
            }, &insertion);
        return;
    }

    const unsigned tail = static_cast<unsigned>(ByteSpan(where, end_) / 0x24);
    if (tail < count) {
        CopySubscriptions(where, end_, Offset(where, count));
        ConstructSubscriptions(end_, count - tail, &held);
        Subscription* const oldEnd = end_;
        end_ = Offset(oldEnd, count);
        FillSubscriptions(where, oldEnd, &held);
        return;
    }
    Subscription* const oldEnd = end_;
    Subscription* const lastCopied = Offset(oldEnd, 0u - count);
    end_ = CopySubscriptions(lastCopied, oldEnd, oldEnd);
    AssignSubscriptionsBackward(where, lastCopied, oldEnd);
    FillSubscriptions(where, Offset(where, count), &held);
}

// 0x006613a0 counts removal attempts, even for an absent handler.
void ObserverList::Remove(unsigned handler) {
    --NFS_OBJ(bss_00925984);
    Subscription* record = begin_;
    Subscription* const savedEnd = end_;
    if (record == savedEnd) return;
    while (record->handler != handler) {
        ++record;
        if (record == end_) return;
    }
    // This helper copies eight words and byte 0x20, leaving padding intact.
    AssignSubscriptions(record + 1, savedEnd, record);
    --end_;
}

// 0x0065eab0. Callbacks may change the end of the subscription range.
void ObserverList::Notify(void* event) {
    Subscription* cursor = begin_;
    if (cursor == end_) return;
    do {
        cursor->Dispatch(event);
        ++cursor;
    } while (cursor != end_);
}

// 0x0065ea80 stores the negation of the incoming low byte.
void ObserverList::SetHandlerValue(unsigned handler, unsigned char value) {
    Subscription* cursor = begin_;
    Subscription* const savedEnd = end_;
    while (cursor != savedEnd) {
        if (cursor->handler == handler) {
            cursor->matchAnyKind = value == 0 ? 1 : 0;
            return;
        }
        ++cursor;
    }
}

bool ObserverList::Empty() const {
    return begin_ == nullptr || ByteSpan(begin_, end_) / 0x24 == 0;
}

// 0x0065ed90 retains signed byte-span rounding before returning pool memory.
void ObserverList::ReleaseStorage() {
    if (begin_ != nullptr) {
        const int count = ByteSpan(begin_, capacityEnd_) / 0x24;
        memory::PoolFree(begin_, static_cast<unsigned>(count * 0x24), nullptr);
    }
    begin_ = nullptr;
    end_ = nullptr;
    capacityEnd_ = nullptr;
}

// Legacy ABI entries for consumers that have not moved to ObserverList yet.
void NFS_THISCALL Unregister_6613a0(void* self, unsigned handler) {
    static_cast<ObserverList*>(self)->Remove(handler);
}
}  // namespace nfs::message

namespace nfs::sweep23 {
void NFS_THISCALL NotifyObservers_65eab0(void* self, void* event) {
    static_cast<message::ObserverList*>(self)->Notify(event);
}
}  // namespace nfs::sweep23

namespace nfs::file {
void NFS_THISCALL MarkEntry_65ea80(void* self, unsigned handler,
                                 unsigned char value) {
    static_cast<message::ObserverList*>(self)->SetHandlerValue(handler, value);
}
}  // namespace nfs::file

namespace nfs::message {
void NFS_THISCALL ReleaseObserverListStorage(void* self) {
    static_cast<ObserverList*>(self)->ReleaseStorage();
}
}  // namespace nfs::message

NFS_BIND_CODE(0x006613a0, nfs::message::Unregister_6613a0);
NFS_DIAGNOSTIC_CODE(0x006613a0, nfs::message::Unregister_6613a0);
NFS_BIND_CODE(0x0065eab0, nfs::sweep23::NotifyObservers_65eab0);
NFS_DIAGNOSTIC_CODE(0x0065eab0, nfs::sweep23::NotifyObservers_65eab0);
NFS_BIND_CODE(0x0065ea80, nfs::file::MarkEntry_65ea80);
NFS_DIAGNOSTIC_CODE(0x0065ea80, nfs::file::MarkEntry_65ea80);
NFS_BIND_CODE(0x0065ed90, nfs::message::ReleaseObserverListStorage);
NFS_DIAGNOSTIC_CODE(0x0065ed90, nfs::message::ReleaseObserverListStorage);
NFS_BIND_CODE(0x0065fc90, nfs::message::ReleaseObserverListStorage);
NFS_DIAGNOSTIC_CODE(0x0065fc90, nfs::message::ReleaseObserverListStorage);
NFS_BIND_CODE(0x00661420, nfs::message::ReleaseObserverListStorage);
NFS_DIAGNOSTIC_CODE(0x00661420, nfs::message::ReleaseObserverListStorage);

namespace nfs::message {

// 0x006651f0: thiscall with no stack words, full EAX=self and bare ret.
void* NFS_THISCALL Construct_6651f0(void* self) {
    return ObserverList::Construct(self);
}

}  // namespace nfs::message

NFS_BIND_CODE(0x006651f0, nfs::message::Construct_6651f0);
NFS_DIAGNOSTIC_CODE(0x006651f0, nfs::message::Construct_6651f0);

namespace nfs::message {

// 0x00665300: legacy thiscall entry, one subscription pointer, ret 4.
void NFS_THISCALL Register_665300(void* self, void* entry) {
    static_cast<ObserverList*>(self)->Register(
        *static_cast<const Subscription*>(entry));
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00665300, nfs::message::Register_665300);
NFS_DIAGNOSTIC_CODE(0x00665300, nfs::message::Register_665300);

namespace nfs::stl {
void NFS_THISCALL InsertN36_662370(void* self, unsigned char* where,
                                 unsigned count, const void* value) {
    static_cast<message::ObserverList*>(self)->InsertCopies(
        reinterpret_cast<message::Subscription*>(where), count,
        *static_cast<const message::Subscription*>(value));
}
void** NFS_THISCALL Insert_663890(void* self, void** out, void* where, void* value) {
    *out = static_cast<message::ObserverList*>(self)->InsertOne(
        static_cast<message::Subscription*>(where),
        *static_cast<const message::Subscription*>(value));
    return out;
}
}  // namespace nfs::stl
NFS_BIND_CODE(0x00662370, nfs::stl::InsertN36_662370);
NFS_DIAGNOSTIC_CODE(0x00662370, nfs::stl::InsertN36_662370);
NFS_BIND_CODE(0x00663890, nfs::stl::Insert_663890);
NFS_DIAGNOSTIC_CODE(0x00663890, nfs::stl::Insert_663890);

namespace nfs::dead {
void** NFS_THISCALL Erase_65fbb0(void* self, void** result, char* where) {
    *result = static_cast<message::ObserverList*>(self)->Erase(
        reinterpret_cast<message::Subscription*>(where));
    return result;
}
}  // namespace nfs::dead
NFS_BIND_CODE(0x0065fbb0, nfs::dead::Erase_65fbb0);
NFS_DIAGNOSTIC_CODE(0x0065fbb0, nfs::dead::Erase_65fbb0);
