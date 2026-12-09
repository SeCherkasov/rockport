#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/database.h"
#include "game/attrib/instances/default_value.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {

CollectionHandle* CollectionHandle::Initialize(Collection* collection, unsigned extra, void* context) {
    this->unknown_00 = context;
    this->collection = collection;
    this->base = 0;
    this->unknown_0c = extra;
    this->flags = 0;
    this->cursor_count = 0;

    if (collection != nullptr) {
        if (collection->data_owner == 0) {
            this->flags = kHandleFlagOwnsData;
        }
        this->base = collection->base;
        ++collection->ref_count;
    }
    return this;
}

void CollectionHandle::Release() {
    ReleaseWithReply();
}

unsigned CollectionHandle::ReleaseWithReply() {
    Collection* const held = collection;
    return held != nullptr ? held->ReleaseReference() : 0u;
}

CollectionHandle* CollectionHandle::CopyFrom(const CollectionHandle& other) {
    this->unknown_00 = other.unknown_00;
    this->collection = other.collection;
    this->base = other.base;
    this->unknown_0c = other.unknown_0c;
    this->flags = other.flags;
    this->cursor_count = 0;

    Collection* const collection = this->collection;
    if (collection != nullptr) {
        // Unlike HandleInit, which writes the whole word, this only adds the
        // bit. A copy of a handle whose flag was set keeps it set even when
        // the collection would not have earned it — a state HandleInit cannot
        // produce, and the original's behaviour all the same.
        if (collection->data_owner == 0) {
            this->flags |= kHandleFlagOwnsData;
        }
        this->base = collection->base;
        ++collection->ref_count;
    }
    return this;
}

CollectionHandle* NFS_THISCALL CollectionHandle::CopyPhysicsVehicle(
    CollectionHandle* self, const CollectionHandle* source) {
    self->CopyFrom(*source);
    self->CompleteDefaultBase(0x50u);
    return self;
}

CollectionHandle* NFS_THISCALL CollectionHandle::CopyMaterial(
    CollectionHandle* self, const CollectionHandle* source) {
    self->CopyFrom(*source);
    self->CompleteDefaultBase(0x90u);
    return self;
}

void CollectionHandle::CompleteDefaultBase(unsigned recordSize) {
    if (static_cast<const volatile CollectionHandle*>(this)->base != 0) {
        return;
    }

    // Construction has acquired its collection; release it if publishing the
    // default base unwinds before the caller receives ownership.
    struct DefaultBase {
        CollectionHandle* volatile destination;
        unsigned recordSize;
    } fallback{this, recordSize};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<DefaultBase*>(payload);
            volatile CollectionHandle* const destination = state.destination;
            destination->base = reinterpret_cast<unsigned>(DefaultValuePtr(state.recordSize));
            state.destination = nullptr;
        },
        [](void* payload) {
            CollectionHandle* const destination =
                static_cast<DefaultBase*>(payload)->destination;
            if (destination != nullptr) {
                destination->Release();
            }
        },
        &fallback);
}

CollectionHandle* CollectionHandle::AssignFrom(const CollectionHandle& other) {
    SetCollection(other.collection);

    // The flags are copied after the call, so the bit HandleSetCollection has
    // just worked out is overwritten by the source's. base is not copied at
    // all — the call above already set it from the new collection.
    this->unknown_00 = other.unknown_00;
    this->unknown_0c = other.unknown_0c;
    this->flags = other.flags;
    return this;
}

void CollectionHandle::StepToParent() {
    if ((this->flags & kHandleFlagOwnsData) == 0) {
        return;
    }

    Collection* const current = this->collection;
    Collection* const parent = current->parent;

    this->collection = parent;
    if (parent != nullptr) {
        this->base = parent->base;
        ++parent->ref_count;
    } else {
        this->base = 0;
    }

    // The reference has already been handed to the parent, so letting the old
    // collection go here cannot free anything the handle still points at.
    current->ReleaseReference();
    this->flags &= ~kHandleFlagOwnsData;
}

void CollectionHandle::SetCollection(Collection* collection) {
    if (collection == this->collection) {
        return;
    }

    // Undo a pending promotion first: otherwise the flag would survive into
    // the new collection and step a handle up a chain it never joined.
    StepToParent();

    Collection* const previous = this->collection;
    if (previous != nullptr) {
        previous->ReleaseReference();
    }

    this->collection = collection;
    if (collection != nullptr) {
        ++collection->ref_count;
        this->base = collection->base;
        if (collection->data_owner == 0) {
            this->flags |= kHandleFlagOwnsData;
            return;
        }
    }
    this->flags &= ~kHandleFlagOwnsData;
}

unsigned CollectionHandle::Key() const {
    Collection* collection = this->collection;
    return collection != nullptr ? collection->name_key : 0;
}

unsigned CollectionHandle::ParentKey() const {
    Collection* collection = this->collection;
    if (collection == nullptr || collection->parent == nullptr) {
        return 0;
    }
    return collection->parent->name_key;
}

bool CollectionHandle::AddAttribute(unsigned key, unsigned count) {
    if ((this->flags & kHandleFlagOwnsData) == 0) {
        return false;
    }
    return this->collection->AddAttribute(key, count);
}

namespace {
struct BindOperation {
    CollectionHandle* handle;
    unsigned classKey;
    unsigned collectionKey;
    unsigned recordSize;
    unsigned extra;
    void* context;
    bool initialized;
};
void BindCollection(void* payload) {
    auto& operation = *static_cast<BindOperation*>(payload);
    Collection* const collection = Database::FindCollection(operation.classKey, operation.collectionKey);
    operation.handle->Initialize(collection, operation.extra, operation.context);
    // Original5e25c6 arms only after Initialize returns. The handle is owned
    // by the caller once the fallback lookup and final store both succeed.
    operation.initialized = true;
    if (operation.handle->base == 0) {
        operation.handle->base = reinterpret_cast<unsigned>(DefaultValuePtr(operation.recordSize));
    }
    operation.initialized = false;
}
void ReleaseFailedBind(void* payload) {
    auto& operation = *static_cast<BindOperation*>(payload);
    if (operation.initialized) {
        operation.initialized = false;
        operation.handle->Release();
    }
}
}
CollectionHandle* CollectionHandle::BindByKey(unsigned classKey,
    unsigned collectionKey, unsigned recordSize, unsigned extra, void* context) {
    BindOperation operation{this, classKey, collectionKey, recordSize, extra, context, false};
    platform::RunWithRuntimeCleanup(BindCollection, ReleaseFailedBind, &operation);
    return this;
}
}  // namespace nfs::attrib
