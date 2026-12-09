#include "game/sim/interface_registry.h"
#include "game/sim/entity.h"
#include "game/sim/attachments.h"

namespace nfs::sim {
namespace {
struct __attribute__((may_alias)) BoundObject {
    unsigned unknown00;
    void* volatile identity;
};

Entity& Owner(EntityInterface* face) {
    return *reinterpret_cast<Entity*>(reinterpret_cast<unsigned>(face) - 0x2cu);
}

EntityInterfaceTable* Table(EntityInterface* face) {
    return reinterpret_cast<EntityInterfaceTable*>(face->link.table);
}

bool SameIdentity(void* held, void* object) {
    void* const volatile heldIdentity = static_cast<BoundObject*>(held)->identity;
    void* const incomingIdentity = static_cast<BoundObject*>(object)->identity;
    return heldIdentity == incomingIdentity;
}
}  // namespace

bool EntityInterface::Attach(void* object) {
    return AttachArgument(object);
}

bool EntityInterface::AttachArgument(void* const& argument) {
    Entity& entity = Owner(this);
    void* const held = entity.held;
    void* const object = *static_cast<void* const volatile*>(&argument);
    if (held != nullptr) {
        if (object != nullptr && SameIdentity(held, object)) return false;
    } else if (object == nullptr) {
        return false;
    }

    void* const registry = static_cast<BoundObject*>(object)->identity;
    void* const face = static_cast<InterfaceRegistry*>(registry)->Find(CodeAddress(0x00402830u));
    if (face != nullptr) {
        void* const previous = entity.held;
        if (previous != nullptr) {
            Table(this)->release(this, previous);
            entity.held = nullptr;
        }
        entity.held = face;
    }
    auto* const observers = reinterpret_cast<SimAttachments*>(entity.observer);
    return observers->Attach(object);
}

bool EntityInterface::Detach(void* object) {
    return DetachArgument(object);
}

bool EntityInterface::DetachArgument(void*& argument) {
    Entity& entity = Owner(this);
    void* const held = entity.held;
    void* const object = *static_cast<void* volatile*>(&argument);
    const bool same = held != nullptr
        ? object != nullptr && SameIdentity(held, object)
        : object == nullptr;
    if (same) entity.held = nullptr;
    // The native tail passes the original argument cell into Detach, which
    // replaces its contents with the selected attachment interface.
    *static_cast<void* volatile*>(&argument) = object;
    auto* const observers = reinterpret_cast<SimAttachments*>(entity.observer);
    return observers->DetachArgument(argument);
}

void EntityInterface::AttachPhysics(void* object) {
    if (object == nullptr) {
        Table(this)->detachPhysics(this);
    } else {
        Table(this)->attach(this, object);
    }
}

void EntityInterface::DetachPhysics() {
    Entity& entity = Owner(this);
    void* const held = entity.held;
    if (held != nullptr) {
        Table(this)->release(this, held);
        entity.held = nullptr;
    }
}
}  // namespace nfs::sim
