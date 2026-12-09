#include "game/attrib/database/current_database.h"
#include "game/attrib/database/deferred_destruction.h"
#include "game/attrib/original_data/objects.h"
#include "game/runtime/exceptions/cxx_exception_record.h"
#include "game/attrib/instances/attrib.h"
#include "game/containers/linked_list.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/legacy/memory.h"
#include "game/string/game_string.h"
#include "game/runtime/exceptions/exception_object.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"

#include <new>

namespace nfs::attrib {
namespace {

static_assert(sizeof(List) == sizeof(containers::NodeList));
static_assert(offsetof(List, head) == offsetof(containers::NodeList, head));
static_assert(offsetof(List, size) == offsetof(containers::NodeList, size));
static_assert(sizeof(ListNode) == sizeof(containers::RingValueNode));
static_assert(offsetof(ListNode, prev) == offsetof(containers::RingLinks, previous));
static_assert(offsetof(ListNode, value) == offsetof(containers::RingValueNode, value));

struct LengthFailure {
    str::GameString message;
    alignas(unsigned) unsigned char exception[0x28];
    bool messageArmed;
};

void ReleaseLengthMessage(void* payload) {
    auto& failure = *static_cast<LengthFailure*>(payload);
    if (failure.messageArmed) {
        failure.messageArmed = false;
        failure.message.Clear();
    }
}

void ThrowLengthFailure(void* payload) {
    auto& failure = *static_cast<LengthFailure*>(payload);
    failure.message.capacity = 15u;
    failure.message.size = 0;
    failure.message.storage.inlineText[0] = '\0';
    failure.message.Assign(
        reinterpret_cast<const char*>(NFS_AT(rdata_008928F8)), 0x10u);
    // 459169/459209 arm only after the message assignment returns.
    failure.messageArmed = true;
    auto* const exception = runtime::MessageException::Construct(
        failure.exception, &failure.message, runtime::MessageExceptionKind::LengthError);
    runtime::RaiseCxxException(exception,
        runtime::MessageException::LengthErrorThrowInfo());
    __builtin_unreachable();
}

[[noreturn]] void ThrowQueueTooLong() {
    LengthFailure failure;
    failure.messageArmed = false;
    platform::RunWithRuntimeCleanup(
        ThrowLengthFailure, ReleaseLengthMessage, &failure);
    __builtin_unreachable();
}

void RemoveFront(List& queue) {
    ListNode* const head = queue.head;
    ListNode* const front = head->next;
    if (front != head) {
        front->prev->next = front->next;
        front->next->prev = front->prev;
        memory::FastMem::Global().Free(front, sizeof(ListNode), memory::kStlTag);
        --queue.size;
    }
}

using DeleteDatabase = void* NFS_THISCALL(void*, unsigned);

}  // namespace

ListNode* DeferredAttributeDestruction::CreateNode(
    ListNode* next, ListNode* previous, void* const* value) {
    void* const storage = memory::FastMem::Global().Allocate(
        sizeof(ListNode), memory::kStlTag);
    auto* const node = storage != nullptr ? new (storage) ListNode : nullptr;
    if (node != nullptr) {
        node->next = next;
        node->prev = previous;
        node->value = *value;
    }
    return node;
}

unsigned DeferredAttributeDestruction::IncreaseSize(List& queue, unsigned count) {
    const unsigned previous = queue.size;
    if (0x3fffffffu - previous < count) {
        ThrowQueueTooLong();
    }
    const unsigned size = previous + count;
    queue.size = size;
    return size;
}

unsigned DeferredAttributeDestruction::Enqueue(void* object, List& queue) {
    const volatile List& fields = queue;
    ListNode* const scannedHead = fields.head;
    for (ListNode* node = scannedHead->next; node != scannedHead;
         node = node->next) {
        if (node->value == object) {
            return reinterpret_cast<unsigned>(node);
        }
    }

    ListNode* const head = fields.head;
    ListNode* const tail = head->prev;
    ListNode* const node = CreateNode(head, tail, &object);
    asm volatile("" ::: "memory");
    const unsigned size = IncreaseSize(queue, 1);
    // The size update can throw before either link is published. The
    // successful reply is that update's result, not a later size read.
    asm volatile("" ::: "memory");
    static_cast<volatile ListNode*>(head)->prev = node;
    ListNode* const previous = static_cast<volatile ListNode*>(node)->prev;
    static_cast<volatile ListNode*>(previous)->next = node;
    return size;
}

void DeferredAttributeDestruction::DrainCollections(List& queue) {
    ListNode* node = queue.head->next;
    if (node == queue.head) {
        return;
    }
    do {
        auto* const collection = static_cast<Collection*>(node->value);
        if (collection->ref_count == 0) {
            collection->Destroy();
            memory::AttributeAllocation::AdjustAccountedBytes(sizeof(Collection), 0);
            memory::Free(collection, sizeof(Collection), nullptr);
        }
        RemoveFront(queue);
        node = queue.head->next;
    } while (node != queue.head);
}

void DeferredAttributeDestruction::DrainClasses(List& queue) {
    ListNode* node = queue.head->next;
    if (node == queue.head) {
        return;
    }
    do {
        auto* const object = static_cast<Class*>(node->value);
        if (object->ref_count == 0) {
            Class* const owner = object->self;
            if (owner != nullptr) {
                owner->Destroy();
                memory::AttributeAllocation::AdjustAccountedBytes(sizeof(Class), 0);
                memory::Free(owner, sizeof(Class), nullptr);
            }
        }
        RemoveFront(queue);
        node = queue.head->next;
    } while (node != queue.head);
}

void Database::QueueCollection(Collection* collection) {
    DeferredAttributeDestruction::Enqueue(collection, self->queue);
}

void Database::Flush() {
    for (;;) {
        Database* root = self;
        if (root->queue.size == 0 && root->class_queue.size == 0) {
            break;
        }
        DeferredAttributeDestruction::DrainCollections(root->queue);
        root = self;
        DeferredAttributeDestruction::DrainClasses(root->class_queue);
    }
    if (!*database::kShutdownRequested) {
        return;
    }
    if (void* const database = ::nfs::attrib::CurrentDatabase()) {
        void* const* const table = *static_cast<void* const* const*>(database);
        reinterpret_cast<DeleteDatabase*>(table[0])(database, 1);
    }
    ::nfs::attrib::CurrentDatabase() = nullptr;
    *database::kShutdownRequested = false;
}

}  // namespace nfs::attrib
