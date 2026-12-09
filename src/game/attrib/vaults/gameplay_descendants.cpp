#include "game/attrib/vaults/gameplay_collections.h"

#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/database.h"
#include "game/attrib/instances/default_value.h"
#include "game/containers/linked_list.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {
namespace {

constexpr unsigned kGameplayClass = 0x5cea9d46u;
constexpr unsigned kChildren = 0x916e0e78u;

enum class TraversalResource { None, Parent, Child, Cursor };

struct DescendantTraversal {
    CollectionHandle* collection;
    containers::NodeList* keys;
    unsigned ancestorKey;
    CollectionHandle parent;
    CollectionHandle child;
    EntryCursor cursor;
    TraversalResource resource;
};

void ReleaseTraversalResource(void* payload) {
    auto& traversal = *static_cast<DescendantTraversal*>(payload);
    const TraversalResource resource = traversal.resource;
    traversal.resource = TraversalResource::None;
    switch (resource) {
    case TraversalResource::Parent: traversal.parent.Release(); break;
    case TraversalResource::Child: traversal.child.Release(); break;
    case TraversalResource::Cursor: traversal.cursor.Release(); break;
    case TraversalResource::None: break;
    }
}

void BindTraversalHandle(DescendantTraversal& traversal, CollectionHandle& handle,
                         unsigned key, TraversalResource resource) {
    handle.Initialize(Database::FindCollection(kGameplayClass, key), 0, nullptr);
    // Original states0/3 own the initialized handle during fallback lookup;
    // states1/4 retain that same ownership during the parent/recursive call.
    traversal.resource = resource;
    if (handle.base == 0) {
        handle.base = reinterpret_cast<unsigned>(DefaultValuePtr(8));
    }
}

unsigned ChildCount(DescendantTraversal& traversal) {
    EntryCursor* const cursor = traversal.collection->FindCursor(&traversal.cursor, kChildren);
    traversal.resource = TraversalResource::Cursor;
    const unsigned count = cursor->Count();
    ReleaseTraversalResource(&traversal);
    return count;
}

void TraverseDescendants(void* payload) {
    auto& traversal = *static_cast<DescendantTraversal*>(payload);
    unsigned parentKey = traversal.collection->ParentKey();
    while (parentKey != 0) {
        if (parentKey == traversal.ancestorKey) {
            unsigned ownKey = traversal.collection->Key();
            auto* const head = traversal.keys->head;
            auto* const node = reinterpret_cast<containers::RingLinks*>(
                containers::NodeList::CreateValueNode(head, head->previous, &ownKey));
            traversal.keys->AddSize(1);
            head->previous = node;
            static_cast<containers::RingLinks*>(node->previous)->next = node;
            break;
        }
        BindTraversalHandle(traversal, traversal.parent, parentKey,
                            TraversalResource::Parent);
        parentKey = traversal.parent.ParentKey();
        ReleaseTraversalResource(payload);
    }

    unsigned count = ChildCount(traversal);
    for (unsigned index = 0; index < count; ++index) {
        const void* value = traversal.collection->ValuePointer(kChildren, static_cast<int>(index));
        if (value == nullptr) {
            value = DefaultValuePtr(4);
        }
        BindTraversalHandle(traversal, traversal.child,
            *static_cast<const unsigned*>(value), TraversalResource::Child);
        GameplayCollections::CollectDescendantKeys(&traversal.child,
            traversal.keys, traversal.ancestorKey);
        ReleaseTraversalResource(payload);
        count = ChildCount(traversal);
    }
}

}  // namespace

void GameplayCollections::CollectDescendantKeys(CollectionHandle* collection,
    containers::NodeList* keys, unsigned ancestorKey) {
    DescendantTraversal traversal;
    traversal.collection = collection;
    traversal.keys = keys;
    traversal.ancestorKey = ancestorKey;
    traversal.resource = TraversalResource::None;
    platform::RunWithRuntimeCleanup(TraverseDescendants, ReleaseTraversalResource, &traversal);
}

}  // namespace nfs::attrib
