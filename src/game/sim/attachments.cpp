#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/sim/attachments.h"
#include "game/sim/interface_registry.h"
#include "core/opaque.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
namespace {
struct __attribute__((may_alias)) ObjectIdentity {
    unsigned unknown00;
    void* volatile identity;
};
struct __attribute__((may_alias)) AttachmentTable {
    void* unknown00;
    using Takes = bool NFS_THISCALL(void*, void*);
    Takes* volatile attach;
    Takes* volatile detach;
    Takes* volatile accepts;
};
struct __attribute__((may_alias)) AttachmentInterface {
    AttachmentTable* volatile table;
};
struct __attribute__((may_alias)) OwnerTable {
    void* unknown00[4];
    using Notify = void NFS_THISCALL(void*, void*);
    Notify* volatile attached;
    Notify* volatile detached;
};
struct __attribute__((may_alias)) AttachmentOwner {
    OwnerTable* volatile table;
};
void* Identity(const void* object) {
    return static_cast<const ObjectIdentity*>(object)->identity;
}
AttachmentInterface* FindInterface(void* object) {
    return static_cast<AttachmentInterface*>(
        static_cast<InterfaceRegistry*>(Identity(Opaque(object)))->Find(
            CodeAddress(0x00402820u)));
}
struct AttachmentNodeProvider {
    static containers::RingLinks* Buynode(containers::NodeList*,
                                          containers::RingLinks* next,
                                          containers::RingLinks* previous,
                                          const void* value) {
        return reinterpret_cast<containers::RingLinks*>(
            containers::NodeList::CreateValueNode(next, previous, value));
    }
    static void Incsize(containers::NodeList* list, unsigned count) {
        list->AddSize(count);
    }
};
void PushBack(SimAttachments* self, void* const* face) {
    self->storage.PushBack<AttachmentNodeProvider>(face);
}
AttachmentNode* FindNodeArgument(AttachmentNode* node, AttachmentNode* last,
                                 void* const& object) {
    if (node != last) {
        void* const wanted = *static_cast<void* const volatile*>(&object);
        while (node->object != wanted) {
            node = node->next;
            if (node == last) break;
        }
    }
    return node;
}
AttachmentNode* FindNode(AttachmentNode* head, const void* face) {
    AttachmentNode* node = head->next;
    while (node != head && node->object != face) node = node->next;
    return node;
}
}
SimAttachments* SimAttachments::Initialize(void* storage, void* owner) {
    return InitializeArgument(storage, owner);
}
SimAttachments* SimAttachments::InitializeArgument(void* storage, void* const& owner) {
    auto* const self = static_cast<SimAttachments*>(storage);
    self->vtable = NFS_AT(attachmentObserverBaseDispatch);
    self->head = static_cast<AttachmentNode*>(
        containers::NodeList::CreateSentinel(sizeof(AttachmentNode)));
    void* const captured = *static_cast<void* const volatile*>(&owner);
    self->count = 0;
    self->owner = captured;
    return self;
}
bool SimAttachments::Attach(void* object) { return AttachArgument(object); }
bool SimAttachments::AttachArgument(void*& object) {
    void* const incoming = *static_cast<void* const volatile*>(&object);
    void* const currentOwner = owner;
    if (incoming != nullptr) {
        if (currentOwner != nullptr) {
            void* const ownerIdentity = Identity(currentOwner);
            if (Identity(incoming) == ownerIdentity) return false;
        }
    } else if (currentOwner == nullptr) return false;
    auto* const face = FindInterface(incoming);
    *static_cast<void* volatile*>(&object) = face;
    if (face == nullptr) return false;
    AttachmentNode* const sentinel = head;
    AttachmentNode* const node = FindNode(sentinel, face);
    if (node != head) return false;
    PushBack(this, &object);
    void* const firstOwner = owner;
    AttachmentTable* const firstTable = face->table;
    bool accepted = firstTable->accepts(face, firstOwner);
    if (!accepted) {
        void* const secondOwner = owner;
        AttachmentTable* const secondTable = face->table;
        accepted = secondTable->attach(face, secondOwner);
    }
    if (accepted) {
        auto* const target = static_cast<AttachmentOwner*>(owner);
        target->table->attached(target, face);
        return true;
    }
    AttachmentNode* const chain = head;
    AttachmentNode* const found = FindNodeArgument(chain->next, chain, object);
    void* after = nullptr;
    storage.Erase(&after, reinterpret_cast<containers::RingLinks*>(found),
                  sizeof(AttachmentNode), false);
    return false;
}
bool SimAttachments::Detach(void* object) { return DetachArgument(object); }
bool SimAttachments::DetachArgument(void*& object) {
    auto* const face = FindInterface(*static_cast<void* const volatile*>(&object));
    *static_cast<void* volatile*>(&object) = face;
    if (face == nullptr) return false;
    AttachmentNode* const sentinel = head;
    AttachmentNode* const node = FindNode(sentinel, face);
    if (node == head) return false;
    if (node != head) {
        AttachmentNode* const previous = node->previous;
        previous->next = node->next;
        AttachmentNode* const next = node->next;
        next->previous = node->previous;
        memory::FastMem::Global().Free(node, sizeof(AttachmentNode), nullptr);
        count = count - 1u;
    }
    void* const firstOwner = owner;
    AttachmentTable* const firstTable = face->table;
    bool notify = !firstTable->accepts(face, firstOwner);
    if (!notify) {
        void* const secondOwner = owner;
        AttachmentTable* const secondTable = face->table;
        notify = secondTable->detach(face, secondOwner);
    }
    if (notify) {
        auto* const target = static_cast<AttachmentOwner*>(owner);
        target->table->detached(target, face);
        return true;
    }
    PushBack(this, &object);
    return false;
}
bool SimAttachments::Contains(const void* object) const {
    AttachmentNode* const sentinel = head;
    AttachmentNode* node = sentinel->next;
    while (node != sentinel) {
        const void* const held = node->object;
        if (object == nullptr) {
            if (held == nullptr) return true;
        } else if (held != nullptr) {
            void* volatile heldIdentity = Identity(held);
            if (Identity(object) == heldIdentity) return true;
        }
        node = node->next;
    }
    return false;
}
void SimAttachments::DetachCount(unsigned firstCount) {
    while (firstCount != 0) {
        AttachmentNode* const sentinel = head;
        AttachmentNode* const first = sentinel->next;
        Detach(first->object);
        firstCount = count;
    }
}
void SimAttachments::DetachAll() { DetachCount(count); }
void SimAttachments::ReleaseList() {
    storage.ClearDetached(sizeof(AttachmentNode));
    AttachmentNode* const sentinel = head;
    if (sentinel != nullptr)
        memory::FastMem::Global().Free(sentinel, sizeof(AttachmentNode), nullptr);
    head = nullptr;
}
struct SimAttachments::Destruction {
    SimAttachments* self;
    volatile bool armed;
};
void SimAttachments::DestroyStorage(void* payload) {
    auto& operation = *static_cast<Destruction*>(payload);
    operation.self->vtable = NFS_AT(attachmentObserverBaseDispatch);
    const unsigned firstCount = operation.self->count;
    operation.armed = true;
    operation.self->DetachCount(firstCount);
    operation.armed = false;
    operation.self->ReleaseList();
}
void SimAttachments::FinishDestruction(void* payload) {
    auto& operation = *static_cast<Destruction*>(payload);
    if (operation.armed) {
        operation.armed = false;
        operation.self->ReleaseList();
    }
}
void SimAttachments::Destroy() {
    Destruction operation{this, false};
    platform::RunWithRuntimeCleanup(DestroyStorage, FinishDestruction, &operation);
}
}  // namespace nfs::sim
