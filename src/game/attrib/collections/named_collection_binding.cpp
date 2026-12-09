#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/database.h"
#include "game/attrib/instances/default_value.h"
#include "core/hash.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {

constexpr unsigned kSurfaceClass = 0xfb111fefu;
constexpr unsigned kSurfaceRecordSize = 0xfcu;

Collection* SurfaceFallback() {
    return CollectionHandle::SurfaceFallbackSlot();
}

CollectionHandle* PublishSurfaceBase(CollectionHandle* handle) {
    if (handle->base == 0) {
        handle->base = reinterpret_cast<unsigned>(DefaultValuePtr(kSurfaceRecordSize));
    }
    return handle;
}

} // namespace

CollectionHandle* NFS_THISCALL OpenSurfaceByKey(
    CollectionHandle* handle, unsigned key, unsigned extra, void* context) {
    handle->Initialize(Database::FindCollection(kSurfaceClass, key), extra, context);
    return PublishSurfaceBase(handle);
}

CollectionHandle* NFS_THISCALL OpenSurfaceFromReference(
    CollectionHandle* handle, CollectionRef* source, unsigned extra, void* context) {
    // Keep the reference binder's borrowed stack argument during resolution.
    CollectionHandle::InitializeFromRefStorage(handle, source, extra, context);
    return PublishSurfaceBase(handle);
}

CollectionHandle* NFS_THISCALL CollectionHandle::BindSurfaceCollection(
    CollectionHandle* self, Collection* source, unsigned extra, void* context) {
    self->Initialize(source, extra, context);
    self->CompleteDefaultBase(kSurfaceRecordSize);
    return self;
}

CollectionHandle* NFS_THISCALL CollectionHandle::CopySurfaceCollection(
    CollectionHandle* self, const CollectionHandle* source) {
    return BindSurfaceCollection(self, source->collection, 0u, nullptr);
}

void CollectionHandle::InitializeDefaultSurface() {
    BindSurfaceCollection(this, nullptr, 0u, nullptr);
    Collection* const volatile& published = SurfaceFallbackSlot();
    Collection* const fallback = published;
    if (fallback == nullptr) return;

    // Only the completed base is owned by this unwind state.
    struct PendingSurface {
        CollectionHandle* volatile handle;
        Collection* fallback;
    } pending{this, fallback};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<PendingSurface*>(payload);
            state.handle->SetCollection(state.fallback);
            state.handle = nullptr;
        },
        [](void* payload) {
            CollectionHandle* const handle = static_cast<PendingSurface*>(payload)->handle;
            if (handle != nullptr) handle->Release();
        },
        &pending);
}

CollectionHandle* NFS_THISCALL CollectionHandle::ConstructDefaultSurface(CollectionHandle* self) {
    self->InitializeDefaultSurface();
    return self;
}

CollectionHandle* NFS_THISCALL CollectionHandle::BindSurfaceOrFallback(
    CollectionHandle* self, Collection* source) {
    BindSurfaceCollection(self, source, 0u, nullptr);
    if (static_cast<const volatile CollectionHandle*>(self)->collection != nullptr) {
        return self;
    }

    // The base constructor has transferred ownership; the second native
    // state-0 scope starts only after checking for a missing collection.
    struct PendingFallback {
        CollectionHandle* volatile destination;
    } fallback{self};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<PendingFallback*>(payload);
            state.destination->SetCollection(SurfaceFallback());
            state.destination = nullptr;
        },
        [](void* payload) {
            CollectionHandle* const destination =
                static_cast<PendingFallback*>(payload)->destination;
            if (destination != nullptr) {
                destination->Release();
            }
        },
        &fallback);
    return self;
}

// The fallback is selected only after the binder has published the handle.
void CollectionHandle::FinishSurfaceBinding(CollectionHandle* self) {
    if (self->collection == nullptr) {
        self->SetCollection(SurfaceFallback());
    }
}

CollectionHandle* NFS_THISCALL CollectionHandle::BindSurfaceByName(
    CollectionHandle* self, const char* name) {
    const unsigned key = name != nullptr ? ::nfs::HashString(name) : 0x90a4d09au;
    OpenSurfaceByKey(self, key, 0, nullptr);
    FinishSurfaceBinding(self);
    return self;
}

CollectionHandle* NFS_THISCALL CollectionHandle::BindSurfaceReference(
    CollectionHandle* self, CollectionRef* source) {
    OpenSurfaceFromReference(self, source, 0, nullptr);
    FinishSurfaceBinding(self);
    return self;
}

CollectionHandle* NFS_THISCALL CollectionHandle::BindSurfaceKey(
    CollectionHandle* self, const unsigned* key_holder) {
    OpenSurfaceByKey(self, *key_holder, 0, nullptr);
    FinishSurfaceBinding(self);
    return self;
}

CollectionHandle* NFS_THISCALL CollectionHandle::BindMaterial(
    CollectionHandle* self, unsigned key, unsigned extra, void* context) {
    self->Initialize(Database::FindCollection(0xd32a743fu, key), extra, context);
    self->CompleteDefaultBase(0x90u);
    return self;
}

CollectionHandle* NFS_THISCALL CollectionHandle::BindFrontend(
    CollectionHandle* self, unsigned key, unsigned extra, void* context) {
    constexpr unsigned frontendClassKey = 0x85885722u;
    constexpr unsigned frontendRecordSize = 0x5cu;
    self->Initialize(Database::FindCollection(frontendClassKey, key), extra, context);
    if (self->base == 0) {
        self->base = reinterpret_cast<unsigned>(DefaultValuePtr(frontendRecordSize));
    }
    return self;
}

CollectionHandle* NFS_THISCALL CollectionHandle::BindFrontendReference(
    CollectionHandle* self, CollectionRef* source, unsigned extra, void* context) {
    InitializeFromRefStorage(self, source, extra, context);
    self->CompleteDefaultBase(0x5cu);
    return self;
}

CollectionHandle* NFS_THISCALL CollectionHandle::BindSpeech(
    CollectionHandle* self, unsigned key, unsigned extra, void* context) {
    constexpr unsigned speechClassKey = 0xc593dd47u;
    constexpr unsigned speechRecordSize = 0x1cu;
    self->Initialize(Database::FindCollection(speechClassKey, key), extra, context);
    if (self->base == 0) {
        self->base = reinterpret_cast<unsigned>(DefaultValuePtr(speechRecordSize));
    }
    return self;
}

CollectionHandle* NFS_THISCALL CollectionHandle::BindGameplay(
    CollectionHandle* self, unsigned key, unsigned extra, void* context) {
    constexpr unsigned gameplayClassKey = 0x5cea9d46u;
    constexpr unsigned gameplayRecordSize = 8u;
    return self->BindByKey(gameplayClassKey, key, gameplayRecordSize, extra, context);
}

CollectionHandle* NFS_THISCALL CollectionHandle::BindEnvironmentEffects(
    CollectionHandle* self, unsigned key, unsigned extra, void* context) {
    constexpr unsigned effectClassKey = 0xebcee74cu;
    constexpr unsigned effectRecordSize = 0x10u;
    self->Initialize(Database::FindCollection(effectClassKey, key), extra, context);
    if (self->base == 0) {
        self->base = reinterpret_cast<unsigned>(DefaultValuePtr(effectRecordSize));
    }
    return self;
}

unsigned CollectionHandle::ReadFrontendBaseKey(CollectionHandle& named,
                                               CollectionHandle& onBase) {
    CollectionHandle* const bound = BindFrontendReference(
        &onBase, reinterpret_cast<CollectionRef*>(named.base), 0, nullptr);
    return bound->Key();
}

unsigned CollectionHandle::FrontendBaseCollectionKey(unsigned collection_key) {
    // Both explicitly released handles stay in the public operation's frame.
    CollectionHandle named;
    BindFrontend(&named, collection_key);
    if (named.collection == nullptr) {
        named.Release();
        return 0xf907e767u;
    }

    CollectionHandle on_base;
    const unsigned answer = ReadFrontendBaseKey(named, on_base);
    on_base.Release();
    named.Release();
    return answer;
}

} // namespace nfs::attrib

NFS_BIND_CODE(0x004b8880, nfs::attrib::CollectionHandle::BindSpeech);
NFS_DIAGNOSTIC_CODE(0x004b8880, nfs::attrib::CollectionHandle::BindSpeech);

NFS_BIND_CODE(0x0051e1a0, nfs::attrib::CollectionHandle::BindFrontend);
NFS_DIAGNOSTIC_CODE(0x0051e1a0, nfs::attrib::CollectionHandle::BindFrontend);

NFS_BIND_CODE(0x005e2580, nfs::attrib::CollectionHandle::BindGameplay);
NFS_DIAGNOSTIC_CODE(0x005e2580, nfs::attrib::CollectionHandle::BindGameplay);
NFS_BIND_CODE(0x0069b6c0, nfs::attrib::CollectionHandle::BindEnvironmentEffects);
NFS_DIAGNOSTIC_CODE(0x0069b6c0, nfs::attrib::CollectionHandle::BindEnvironmentEffects);

NFS_BIND_CODE(0x004b8640, nfs::attrib::OpenSurfaceByKey);
NFS_DIAGNOSTIC_CODE(0x004b8640, nfs::attrib::OpenSurfaceByKey);
NFS_BIND_CODE(0x006e8070, nfs::attrib::OpenSurfaceFromReference);
NFS_DIAGNOSTIC_CODE(0x006e8070, nfs::attrib::OpenSurfaceFromReference);

NFS_BIND_CODE(0x006eda90, nfs::attrib::CollectionHandle::BindSurfaceByName);
NFS_DIAGNOSTIC_CODE(0x006eda90, nfs::attrib::CollectionHandle::BindSurfaceByName);
NFS_BIND_CODE(0x006e9600, nfs::attrib::CollectionHandle::BindSurfaceReference);
NFS_DIAGNOSTIC_CODE(0x006e9600, nfs::attrib::CollectionHandle::BindSurfaceReference);
NFS_BIND_CODE(0x006edb10, nfs::attrib::CollectionHandle::BindSurfaceKey);
NFS_DIAGNOSTIC_CODE(0x006edb10, nfs::attrib::CollectionHandle::BindSurfaceKey);
NFS_BIND_CODE(0x007a8fe0, nfs::attrib::CollectionHandle::FrontendBaseCollectionKey);
NFS_DIAGNOSTIC_CODE(0x007a8fe0, nfs::attrib::CollectionHandle::FrontendBaseCollectionKey);

NFS_BIND_CODE(0x00467c30, nfs::attrib::CollectionHandle::BindSurfaceCollection);
NFS_DIAGNOSTIC_CODE(0x00467c30, nfs::attrib::CollectionHandle::BindSurfaceCollection);
NFS_BIND_CODE(0x006e9660, nfs::attrib::CollectionHandle::BindSurfaceOrFallback);
NFS_DIAGNOSTIC_CODE(0x006e9660, nfs::attrib::CollectionHandle::BindSurfaceOrFallback);

NFS_BIND_CODE(0x0056d0d0, nfs::attrib::CollectionHandle::BindFrontendReference);
NFS_DIAGNOSTIC_CODE(0x0056d0d0, nfs::attrib::CollectionHandle::BindFrontendReference);

NFS_BIND_CODE(0x006cf230, nfs::attrib::CollectionHandle::BindMaterial);
NFS_DIAGNOSTIC_CODE(0x006cf230, nfs::attrib::CollectionHandle::BindMaterial);
NFS_BIND_CODE(0x006be360, nfs::attrib::CollectionHandle::CopyMaterial);
NFS_DIAGNOSTIC_CODE(0x006be360, nfs::attrib::CollectionHandle::CopyMaterial);

NFS_BIND_CODE(0x00467ce0, nfs::attrib::CollectionHandle::CopySurfaceCollection);
NFS_DIAGNOSTIC_CODE(0x00467ce0, nfs::attrib::CollectionHandle::CopySurfaceCollection);
NFS_BIND_CODE(0x004aaa60, nfs::attrib::CollectionHandle::ConstructDefaultSurface);
NFS_DIAGNOSTIC_CODE(0x004aaa60, nfs::attrib::CollectionHandle::ConstructDefaultSurface);
