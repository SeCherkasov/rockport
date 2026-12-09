#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/world/streaming/track_streamer_user_memory.h"
#include "game/world/roads/trackstreamer.h"
#include "game/audio/banks/aems_manager.h"
#include "game/memory/legacy/memory.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::audio {
namespace {
void ClearSlotCounts() {
    *OpaqueAt<volatile unsigned>(NFS_AT(bss_00911ED4)) = 0;
    *OpaqueAt<volatile unsigned>(NFS_AT(bss_00911ED4, 4)) = 0;
    *OpaqueAt<volatile unsigned>(NFS_AT(bss_00911ED4, 8)) = 0;
    *OpaqueAt<volatile unsigned>(NFS_AT(bss_00911ED4, 0xc)) = 0;
}
}  // namespace

AemsManager* AemsManager::Global() {
    return OpaqueAt<AemsManager>(NFS_AT(bss_00912270));
}

// Startup slot 0x008EA260 registers this destructor after construction.
void DestroySharedAemsManager() {
    AemsManager::Global()->Destroy();
}

int InitializeSharedAemsManager() {
    AemsManager::Global()->Construct();
    return runtime::ExitRegistry::RegisterAtExit(DestroySharedAemsManager);
}

struct AemsManager::Lifetime {
    AemsManager* manager;
    volatile int stage;
};

void AemsManager::ReleaseMember(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    AemsManager* const manager = lifetime.manager;
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    switch (stage) {
        case 4:
            manager->eventBuffers.Clear();
            break;
        case 3:
            manager->loadTable.Clear();
            break;
        case 2:
            manager->pending.Destroy();
            break;
        case 1:
            manager->bankSlots.Destroy();
            break;
        case 0:
            static_cast<volatile AemsManager*>(manager)->vtable =
                NFS_AT(soundObjectBaseDispatch);
            break;
    }
}

void AemsManager::UnwindMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0) {
        // RuntimeCleanup also runs the remaining ladder on normal return from
        // ReleaseMember; a throwing member still leaves the lower credits live.
        platform::RunWithRuntimeCleanup(ReleaseMember, UnwindMembers, payload);
    }
}

void AemsManager::ConstructMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    AemsManager* const manager = lifetime.manager;
    auto* const fields = static_cast<volatile AemsManager*>(manager);
    lifetime.stage = 0;
    fields->vtable = NFS_AT(rdata_00897928, 0x10);
    fields->transferMemory = nullptr;
    manager->bankSlots.Initialize();
    lifetime.stage = 1;
    manager->pending.Initialize();
    fields->loadTable.entries = nullptr;
    fields->loadTable.count = 0;
    fields->loadTable.cursor = 0;
    fields->loadTable.size = 0;
    fields->eventBuffers.begin = nullptr;
    fields->eventBuffers.end = nullptr;
    fields->eventBuffers.capacity = nullptr;
    fields->eventBufferCount = 0;
    fields->settingsCount = -1;
    fields->transferLimit = 0x10000;
    fields->selectedEvent = -1;
    fields->currentLoad = nullptr;
    fields->alternateLoad = nullptr;
    fields->outstanding = 0;
    fields->restart = 0;
    fields->completion = nullptr;

    unsigned char* const held = Opaque(fields->eventBuffers.begin);
    lifetime.stage = 4;
    manager->eventBuffers.ClearCaptured(held);
    manager->pending.Clear();
    manager->bankSlots.Clear();
    fields->field_b0 = 0;
    fields->field_b4 = 0;
    lifetime.stage = -1;
}

AemsManager* AemsManager::Construct() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(ConstructMembers, UnwindMembers, &lifetime);
    return this;
}

void AemsManager::DestroyMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    AemsManager* const manager = lifetime.manager;
    auto* const fields = static_cast<volatile AemsManager*>(manager);
    fields->vtable = NFS_AT(rdata_00897928, 0x10);
    unsigned char* const held = fields->eventBuffers.begin;
    lifetime.stage = 4;
    manager->eventBuffers.ClearCaptured(held);
    const unsigned kind = fields->transferKind;
    if (kind == 3) {
        void* const block = fields->transferMemory;
        if (block != nullptr) {
            memory::HeapFree(block);
        }
    } else if (kind == 1) {
        memory::HeapFree(fields->transferMemory);
    } else if (kind == 2) {
        world::ReleaseTrackUserMemory(
            &::nfs::world::TrackStreamer::Current(), fields->transferMemory);
    }
    fields->transferMemory = nullptr;
    fields->currentLoad = nullptr;

    unsigned char* const remaining = fields->eventBuffers.begin;
    lifetime.stage = 3;
    manager->eventBuffers.ClearCaptured(remaining);
    lifetime.stage = 2;
    manager->loadTable.Clear();
    lifetime.stage = 1;
    manager->pending.Destroy();
    lifetime.stage = 0;
    manager->bankSlots.Destroy();
    fields->vtable = NFS_AT(soundObjectBaseDispatch);
    lifetime.stage = -1;
}

void AemsManager::Destroy() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(DestroyMembers, UnwindMembers, &lifetime);
}

AemsManager* NFS_THISCALL AemsManager::Delete(AemsManager* self, unsigned flags) {
    self->Destroy();
    if ((flags & 1u) != 0 && self != nullptr) {
        memory::HeapFree(self);
    }
    return self;
}

void AemsManager::Initialize() {
    auto* const fields = static_cast<volatile AemsManager*>(this);
    fields->state = 0;
    void* const sound = *OpaqueAt<void*>(NFS_AT(bss_00911FA8));
    void* const settings = *reinterpret_cast<void**>(
        static_cast<unsigned char*>(sound) + 0x94);
    const int room = CodeAt<int NFS_THISCALL(void*)>(0x004abe60u)(settings);
    fields->settingsCount = room;
    if (room > 0) {
        eventBuffers.ResizeFill(static_cast<unsigned>(room), 0);
    }
    for (unsigned index = 0; index < 7; ++index) {
        LoadEventSystem(index, 2);
    }
    fields->listingCursor = -1;
    fields->listingCount = 0;
    pending.Clear();
    bankSlots.ReleaseBanks();
    fields->field_b0 = fields->field_b4;
    ClearSlotCounts();
}

void AemsManager::InitializeSlots(unsigned ignored) {
    static_cast<void>(ignored);
    if (*OpaqueAt<volatile unsigned>(NFS_AT(bss_00912078)) != 0) {
        return;
    }
    bankSlots.ReleaseBanks();
    auto* const fields = static_cast<volatile AemsManager*>(this);
    fields->field_b0 = fields->field_b4;
    const auto* const pairs = OpaqueAt<const volatile unsigned>(NFS_AT(rdata_00896364));
    const auto* const counts = OpaqueAt<const volatile int>(NFS_AT(bss_00911ED4));
    for (unsigned kind = 0; kind < 4; ++kind) {
        const unsigned size = pairs[kind * 2 + 1];
        const unsigned charged = pairs[kind * 2];
        const int count = counts[kind];
        bankSlots.Register(kind, count, charged, size, this->field_b0);
    }
}

void AemsManager::ReleaseSlots(int ignored) {
    static_cast<void>(ignored);
    bankSlots.ReleaseBanks();
    auto* const fields = static_cast<volatile AemsManager*>(this);
    fields->field_b0 = fields->field_b4;
    ClearSlotCounts();
}

void AemsManager::ResetLoads() {
    auto* const fields = static_cast<volatile AemsManager*>(this);
    fields->listingCursor = -1;
    fields->listingCount = 0;
    pending.Clear();
    bankSlots.ReleaseBanks();
    fields->field_b0 = fields->field_b4;
    ClearSlotCounts();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008855f0, nfs::audio::InitializeSharedAemsManager);
NFS_DIAGNOSTIC_CODE(0x008855f0, nfs::audio::InitializeSharedAemsManager);
NFS_BIND_CODE(0x0088e210, nfs::audio::DestroySharedAemsManager);
NFS_DIAGNOSTIC_CODE(0x0088e210, nfs::audio::DestroySharedAemsManager);

NFS_BIND_CODE(0x004ce370, nfs::audio::AemsManager::Delete);
NFS_DIAGNOSTIC_CODE(0x004ce370, nfs::audio::AemsManager::Delete);
