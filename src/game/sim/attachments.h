#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/containers/linked_list.h"

namespace nfs::sim {
struct SimAttachmentEntries;
struct __attribute__((may_alias)) AttachmentNode {
    AttachmentNode* volatile next;
    AttachmentNode* volatile previous;
    void* volatile object;
};

// The allocator word at +4 is left intact. Nodes hold attachment interfaces,
// whose object identity is the COM list at +4 rather than the interface address.
struct __attribute__((may_alias)) SimAttachments {
    unsigned volatile vtable;
    union {
        struct {
            unsigned unknown04;
            AttachmentNode* volatile head;
            unsigned volatile count;
        };
        containers::NodeList storage;
    };
    void* volatile owner;

    static SimAttachments* Initialize(void* storage, void* owner);
    bool Attach(void* object);
    bool Detach(void* object);
    bool Contains(const void* object) const;
    void DetachAll();
    void Destroy();

private:
    friend struct SimAttachmentEntries;
    friend struct EntityInterface;
    struct Destruction;
    static SimAttachments* InitializeArgument(void* storage, void* const& owner);
    bool AttachArgument(void*& object);
    bool DetachArgument(void*& object);
    void DetachCount(unsigned firstCount);
    void ReleaseList();
    static void DestroyStorage(void* operation);
    static void FinishDestruction(void* operation);
};
static_assert(sizeof(AttachmentNode) == 12);
static_assert(offsetof(AttachmentNode, object) == 8);
static_assert(sizeof(SimAttachments) == 20);
static_assert(offsetof(SimAttachments, head) == 8);
static_assert(offsetof(SimAttachments, count) == 12);
static_assert(offsetof(SimAttachments, owner) == 16);
static_assert(offsetof(SimAttachments, storage) == 4);
}  // namespace nfs::sim
