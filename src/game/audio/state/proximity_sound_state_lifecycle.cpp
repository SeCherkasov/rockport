#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/controllers/sound_object_base.h"
#include "game/audio/state/audio_pool_storage.h"
#include "game/memory/legacy/memory.h"
#include "game/audio/state/proximity_sound_state_manager.h"
#include "game/containers/linked_list.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep26 { void NFS_THISCALL Reset_4fa050(void*); }
namespace nfs::stl {
void NFS_THISCALL ListClear_4ea770(void*);
void NFS_THISCALL ElementFree_4f5290(void*);
}

namespace nfs::audio {
namespace {
struct Lifetime {
    ProximitySoundStateManager* held;
    ProximitySoundStateManager* volatile cleanupSelf;
    volatile int stage = -1;
    volatile bool completed = false;
};
void UnwindLifetime(void*);
void ReleaseCredit(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    // Both native maps advance their state before running the corresponding action.
    ProximitySoundStateManager* const self = lifetime.cleanupSelf;
    if (stage == 1)
        stl::ElementFree_4f5290(reinterpret_cast<unsigned char*>(self) + 0x1c);
    else if (stage == 0)
        static_cast<SoundObjectBase*>(static_cast<void*>(self))->RestoreDispatch();
}
void UnwindLifetime(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (!lifetime.completed && lifetime.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, UnwindLifetime, payload);
}
void ConstructLifetime(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const fields = static_cast<volatile ProximitySoundStateManager*>(lifetime.held);
    fields->field_c = 0;
    fields->field_14 = 0;
    fields->field_4 = 0;
    fields->field_8 = 0;
    fields->field_18 = 0;
    fields->field_10 = nullptr;
    lifetime.stage = 0;
    fields->field_0 = NFS_AT_INT(rdata_00899664, 0x498);
    fields->field_20 = containers::NodeList::CreateSentinel(0x0c);
    fields->field_24 = 0;
    lifetime.stage = 1;
    sweep26::Reset_4fa050(lifetime.held);
    // Native state1 remains armed until the normal frame is unlinked.
    lifetime.completed = true;
}
void* ReadPointer(void* object, unsigned offset) {
    return *reinterpret_cast<void* const volatile*>(
        static_cast<unsigned char*>(object) + offset);
}
void DestroyLifetime(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const fields = static_cast<volatile ProximitySoundStateManager*>(lifetime.held);
    fields->field_0 = NFS_AT_INT(rdata_00899664, 0x498);
    void* const head = fields->field_20;
    void* node = ReadPointer(head, 0);
    const bool nonempty = node != head;
    lifetime.stage = 1;
    if (nonempty) {
        do {
            void* const source = ReadPointer(node, 8);
            if (source != nullptr) {
                using Unregister = void NFS_THISCALL(void*);
                CodeAt<Unregister>(0x004f24d0u)(static_cast<unsigned char*>(source) + 4);
                memory::runtime::Release(source);
            }
            node = ReadPointer(node, 0);
        } while (node != fields->field_20);
    }
    auto* const ring = reinterpret_cast<unsigned char*>(lifetime.held) + 0x1c;
    stl::ListClear_4ea770(ring);
    lifetime.stage = 0;
    stl::ListClear_4ea770(ring);
    void* const sentinel = fields->field_20;
    if (sentinel != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, sentinel, 0x0c, nullptr);
    }
    fields->field_20 = nullptr;
    fields->field_0 = NFS_AT_INT(soundObjectBaseDispatch);
    // Native state0 likewise survives the normal inline base teardown.
    lifetime.completed = true;
}
}

ProximitySoundStateManager* ProximitySoundStateManager::Construct() {
    Lifetime lifetime{this, this};
    platform::RunWithRuntimeCleanup(ConstructLifetime, UnwindLifetime, &lifetime);
    return this;
}
void ProximitySoundStateManager::Destroy() {
    Lifetime lifetime{this, this};
    platform::RunWithRuntimeCleanup(DestroyLifetime, UnwindLifetime, &lifetime);
}
ProximitySoundStateManager* ProximitySoundStateManager::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        using ReleaseStorage = void NFS_THISCALL(void*, void*);
        CodeAt<ReleaseStorage>(0x004ac0e0u)(
            ::nfs::audio::kPool, this);
    }
    return this;
}
void* NFS_THISCALL ProximitySoundStateManager::ConstructEntry(void* self) {
    return static_cast<ProximitySoundStateManager*>(self)->Construct();
}
void NFS_THISCALL ProximitySoundStateManager::DestroyEntry(void* self) {
    static_cast<ProximitySoundStateManager*>(self)->Destroy();
}
ProximitySoundStateManager* ProximitySoundStateManager::DeleteIncoming(
    ProximitySoundStateManager* self, const volatile unsigned* flags) {
    return self->Delete(*flags);
}
void* NFS_THISCALL ProximitySoundStateManager::DeleteEntry(void*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "lea 8(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\tret $4"
        : : [body] "i"(&ProximitySoundStateManager::DeleteIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004fa0c0, nfs::audio::ProximitySoundStateManager::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x004fa0c0, nfs::audio::ProximitySoundStateManager::ConstructEntry);
NFS_BIND_CODE(0x004f7880, nfs::audio::ProximitySoundStateManager::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x004f7880, nfs::audio::ProximitySoundStateManager::DestroyEntry);
NFS_BIND_CODE(0x004f9000, nfs::audio::ProximitySoundStateManager::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x004f9000, nfs::audio::ProximitySoundStateManager::DeleteEntry);
