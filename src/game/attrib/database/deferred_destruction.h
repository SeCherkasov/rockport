#pragma once

#include "game/attrib/database/database.h"

namespace nfs::attrib {

// These queues borrow their objects until a drain rechecks the reference
// count. Queue nodes belong to FastMem; objects use the current allocator.
class DeferredAttributeDestruction {
public:
    static ListNode* CreateNode(ListNode* next, ListNode* previous,
                                void* const* value);
    static unsigned IncreaseSize(List& queue, unsigned count);
    // The native reply is the existing node word, or the new queue size.
    static unsigned Enqueue(void* object, List& queue);
    static void DrainCollections(List& queue);
    static void DrainClasses(List& queue);
};

namespace detail {
// The deleting entry's flag belongs to the ABI, rather than to a queued
// reference release. It returns the original address even after deletion.
Collection* DeleteCollectionWithFlags(Collection* collection, unsigned flags);
Class* DeleteClassWithFlags(Class* object, unsigned flags);
}

}  // namespace nfs::attrib
