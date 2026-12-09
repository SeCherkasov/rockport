#include "game/sim/cinematic_storage.h"
#include "game/sim/model_object.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {

// 0x006E9F20: thiscall1, semantic void, caller's receiver is the model base.
void NFS_THISCALL ModelObject::EnsureServiceHandle(ModelObject* model, void* word) {
    using BuildFn = void*(void*, void*, void*, unsigned, float);
    if (model->heldService != nullptr || word == nullptr) {
        return;
    }
    auto* const base = reinterpret_cast<unsigned char*>(model);
    const unsigned tick = *reinterpret_cast<unsigned*>(::nfs::sim::CinematicClockAddress());
    model->heldService = ::nfs::CodeAt<BuildFn>(0x006459e0u)(
        base + 0x10, base + 0x40, word, tick, 1.0f);
}

// 0x006E9F80: release the held sound through the model attachment interface.
void NFS_THISCALL ModelObject::ReleaseHeldSound(ModelObject* model) {
    using ReleaseFn = void NFS_THISCALL(void*, void*);
    void* const handle = model->heldSound;
    if (handle == nullptr) {
        return;
    }
    RegisteredInterface* const owner = &model->attachmentInterface;
    ReleaseFn* const release = reinterpret_cast<ReleaseFn**>(owner->table)[2];
    release(owner, handle);
    model->heldSound = nullptr;
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006e9f20, nfs::sim::ModelObject::EnsureServiceHandle);
NFS_DIAGNOSTIC_CODE(0x006e9f20, nfs::sim::ModelObject::EnsureServiceHandle);
NFS_BIND_CODE(0x006e9f80, nfs::sim::ModelObject::ReleaseHeldSound);
NFS_DIAGNOSTIC_CODE(0x006e9f80, nfs::sim::ModelObject::ReleaseHeldSound);
